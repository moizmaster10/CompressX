// Complexity:
// - is_safe_relative_path / resolve_safe_extract_path: O(L) time, O(L) space where L = path length

#include "filesystem/path_utils.hpp"

#include <cctype>

namespace compressx::filesystem {

bool is_safe_relative_path(const std::string& archive_path) noexcept {
    if (archive_path.empty()) return false;
    if (archive_path.front() == '/' || archive_path.front() == '\\') return false;
    if (archive_path.size() >= 2 &&
        std::isalpha(static_cast<unsigned char>(archive_path[0])) &&
        archive_path[1] == ':') {
        return false;
    }

    for (char c : archive_path) {
        if (c == '\0' || c == '\\') return false;
    }

    const std::size_t end = (archive_path.back() == '/') ? archive_path.size() - 1 : archive_path.size();
    if (end == 0) return false; // just "/"

    std::size_t start = 0;
    while (start < end) {
        std::size_t slash = archive_path.find('/', start);
        if (slash == std::string::npos || slash > end) {
            slash = end;
        }
        const std::size_t len = slash - start;
        if (len == 0) return false; // "//"
        if (len == 1 && archive_path[start] == '.') return false;
        if (len == 2 && archive_path[start] == '.' && archive_path[start + 1] == '.') return false;
        start = slash + 1;
    }

    return true;
}

bool resolve_safe_extract_path(const std::filesystem::path& dest_dir,
                               const std::string& archive_path,
                               std::filesystem::path& out_path) {
    if (!is_safe_relative_path(archive_path)) {
        return false;
    }

    std::string trimmed = archive_path;
    if (!trimmed.empty() && trimmed.back() == '/') {
        trimmed.pop_back();
    }
    if (trimmed.empty()) return false;

    const std::filesystem::path rel = std::filesystem::u8path(trimmed).lexically_normal();
    if (rel.is_absolute() || rel.has_root_name() || rel.has_root_directory()) {
        return false;
    }
    for (const auto& part : rel) {
        if (part == "..") return false;
    }

    out_path = dest_dir / rel;
    return true;
}

} // namespace compressx::filesystem
