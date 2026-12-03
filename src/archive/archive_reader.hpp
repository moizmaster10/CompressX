#pragma once

// Complexity:
// - open: O(F + B) where F = fileCount, B = blockCount
// - extract / test_integrity: O(total_bytes)

#include <filesystem>
#include <fstream>
#include <string>
#include <vector>

#include "archive/archive_index.hpp"
#include "integrity/recovery_manager.hpp"

namespace compressx::archive {

class ArchiveReader {
public:
    bool open(const std::filesystem::path& archive_path, std::string* err = nullptr);

    const ArchiveIndex& index() const noexcept { return index_; }
    const std::vector<FileEntry>& list() const noexcept { return index_.files; }

    bool extract(const std::filesystem::path& dest_dir,
                 const std::string& filter_path = "",
                 std::string* err = nullptr,
                 integrity::RecoveryReport* report = nullptr);

    bool test_integrity(std::string* err = nullptr,
                        integrity::RecoveryReport* report = nullptr);

private:
    std::filesystem::path archive_path_;
    ArchiveIndex index_;
    bool is_open_ = false;

    bool process_file(std::ifstream& in,
                      const FileEntry& fe,
                      std::ofstream* out_file,
                      std::string* err,
                      integrity::RecoveryReport* report) const;

    bool try_recover_block(std::ifstream& in,
                           uint64_t global_block_idx,
                           const BlockHeader& target_bh,
                           std::vector<uint8_t>& out_raw) const;
};

} // namespace compressx::archive
