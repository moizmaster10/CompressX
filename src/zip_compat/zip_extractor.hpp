#pragma once

// Complexity:
// - extract_zip: O(E + total_bytes) where E = number of ZIP entries

#include <cstdint>
#include <filesystem>
#include <string>
#include <vector>

namespace compressx::zip_compat {

struct ZipEntryInfo {
    std::string path;
    uint64_t uncompressed_size = 0;
    bool is_dir = false;
};

/// Lists entries in a .zip archive after validating paths with the CompressX path sanitizer.
bool list_zip(const std::filesystem::path& zip_path,
              std::vector<ZipEntryInfo>& out_entries,
              std::string* err = nullptr);

/// Extracts a .zip archive (extract-only) into `dest_dir`, validating every entry path
/// with `compressx::filesystem::resolve_safe_extract_path` to prevent path traversal.
bool extract_zip(const std::filesystem::path& zip_path,
                 const std::filesystem::path& dest_dir,
                 std::string* err = nullptr);

} // namespace compressx::zip_compat
