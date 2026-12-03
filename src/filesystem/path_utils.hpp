#pragma once

// Complexity:
// - is_safe_relative_path / resolve_safe_extract_path: O(L) time, O(L) space where L = path length

#include <filesystem>
#include <string>

namespace compressx::filesystem {

/// Validates that `archive_path` is a safe relative UTF-8 path using forward slashes:
/// rejects empty paths, null bytes, drive letters, backslashes, leading '/', and '.' or '..' segments.
bool is_safe_relative_path(const std::string& archive_path) noexcept;

/// Resolves `archive_path` under `dest_dir` after validating safety.
/// Returns false if `archive_path` is unsafe or escapes `dest_dir`.
bool resolve_safe_extract_path(const std::filesystem::path& dest_dir,
                               const std::string& archive_path,
                               std::filesystem::path& out_path);

} // namespace compressx::filesystem
