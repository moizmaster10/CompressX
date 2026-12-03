// Complexity:
// - list_zip: O(E) where E = ZIP entries
// - extract_zip: O(E + total_bytes)

#include "zip_compat/zip_extractor.hpp"

#include <mz.h>
#include <mz_strm.h>
#include <mz_zip.h>
#include <mz_zip_rw.h>

#include <system_error>

#include "filesystem/path_utils.hpp"

namespace compressx::zip_compat {

namespace {

std::string normalize_zip_entry_name(const char* raw_name) {
    std::string s = raw_name ? raw_name : "";
    for (char& c : s) {
        if (c == '\\') c = '/';
    }
    return s;
}

} // namespace

bool list_zip(const std::filesystem::path& zip_path,
              std::vector<ZipEntryInfo>& out_entries,
              std::string* err) {
    out_entries.clear();
    void* reader = mz_zip_reader_create();
    if (!reader) {
        if (err) *err = "Failed to create minizip-ng reader";
        return false;
    }

    const std::string zip_str = zip_path.u8string();
    if (mz_zip_reader_open_file(reader, zip_str.c_str()) != MZ_OK) {
        if (err) *err = "Failed to open ZIP file: " + zip_path.string();
        mz_zip_reader_delete(&reader);
        return false;
    }

    int32_t rc = mz_zip_reader_goto_first_entry(reader);
    while (rc == MZ_OK) {
        mz_zip_file* file_info = nullptr;
        if (mz_zip_reader_entry_get_info(reader, &file_info) != MZ_OK || !file_info) {
            if (err) *err = "Failed to read ZIP entry metadata";
            mz_zip_reader_close(reader);
            mz_zip_reader_delete(&reader);
            return false;
        }
        const std::string name = normalize_zip_entry_name(file_info->filename);
        if (!compressx::filesystem::is_safe_relative_path(name)) {
            if (err) *err = "Unsafe path in ZIP archive: " + name;
            mz_zip_reader_close(reader);
            mz_zip_reader_delete(&reader);
            return false;
        }
        ZipEntryInfo info;
        info.path = name;
        info.uncompressed_size = static_cast<uint64_t>(file_info->uncompressed_size);
        info.is_dir = (mz_zip_reader_entry_is_dir(reader) == MZ_OK) ||
                      (!name.empty() && name.back() == '/');
        out_entries.push_back(std::move(info));

        rc = mz_zip_reader_goto_next_entry(reader);
    }

    mz_zip_reader_close(reader);
    mz_zip_reader_delete(&reader);

    if (rc != MZ_END_OF_LIST && rc != MZ_OK) {
        if (err) *err = "Error iterating ZIP entries";
        return false;
    }
    return true;
}

bool extract_zip(const std::filesystem::path& zip_path,
                 const std::filesystem::path& dest_dir,
                 std::string* err) {
    void* reader = mz_zip_reader_create();
    if (!reader) {
        if (err) *err = "Failed to create minizip-ng reader";
        return false;
    }

    const std::string zip_str = zip_path.u8string();
    if (mz_zip_reader_open_file(reader, zip_str.c_str()) != MZ_OK) {
        if (err) *err = "Failed to open ZIP file: " + zip_path.string();
        mz_zip_reader_delete(&reader);
        return false;
    }

    std::error_code ec;
    int32_t rc = mz_zip_reader_goto_first_entry(reader);
    while (rc == MZ_OK) {
        mz_zip_file* file_info = nullptr;
        if (mz_zip_reader_entry_get_info(reader, &file_info) != MZ_OK || !file_info) {
            if (err) *err = "Failed to read ZIP entry metadata";
            mz_zip_reader_close(reader);
            mz_zip_reader_delete(&reader);
            return false;
        }

        const std::string name = normalize_zip_entry_name(file_info->filename);
        std::filesystem::path target;
        if (!compressx::filesystem::resolve_safe_extract_path(dest_dir, name, target)) {
            if (err) *err = "Rejected unsafe ZIP path: " + name;
            mz_zip_reader_close(reader);
            mz_zip_reader_delete(&reader);
            return false;
        }

        const bool is_dir = (mz_zip_reader_entry_is_dir(reader) == MZ_OK) ||
                            (!name.empty() && name.back() == '/');
        if (is_dir) {
            std::filesystem::create_directories(target, ec);
            if (ec) {
                if (err) *err = "Failed to create directory: " + target.string();
                mz_zip_reader_close(reader);
                mz_zip_reader_delete(&reader);
                return false;
            }
        } else {
            if (target.has_parent_path()) {
                std::filesystem::create_directories(target.parent_path(), ec);
                if (ec) {
                    if (err) *err = "Failed to create parent directory: " + target.parent_path().string();
                    mz_zip_reader_close(reader);
                    mz_zip_reader_delete(&reader);
                    return false;
                }
            }
            const std::string target_str = target.u8string();
            if (mz_zip_reader_entry_save_file(reader, target_str.c_str()) != MZ_OK) {
                if (err) *err = "Failed to extract ZIP entry: " + name;
                mz_zip_reader_close(reader);
                mz_zip_reader_delete(&reader);
                return false;
            }
        }

        rc = mz_zip_reader_goto_next_entry(reader);
    }

    mz_zip_reader_close(reader);
    mz_zip_reader_delete(&reader);

    if (rc != MZ_END_OF_LIST && rc != MZ_OK) {
        if (err) *err = "Error iterating ZIP entries";
        return false;
    }
    return true;
}

} // namespace compressx::zip_compat
