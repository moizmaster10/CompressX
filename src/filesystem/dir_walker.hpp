#pragma once

// Complexity:
// - walk_inputs: O(N) time where N = total filesystem entries visited, O(D) stack space (iterative Stack)

#include <cstdint>
#include <filesystem>
#include <string>
#include <vector>

namespace compressx::filesystem {

struct DiscoveredEntry {
    std::filesystem::path disk_path;
    std::string archive_path; // forward-slash relative path; ends with '/' for directories
    bool is_dir = false;
    uint64_t size = 0;
    int64_t mtime = 0;
};

/// Iteratively traverses `inputs` (files and directories) using `dsa::Stack`.
/// Emits files (including empty files) and empty directories.
bool walk_inputs(const std::vector<std::filesystem::path>& inputs,
                 std::vector<DiscoveredEntry>& out_entries,
                 std::string* err = nullptr);

} // namespace compressx::filesystem
