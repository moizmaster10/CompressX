// Complexity:
// - walk_inputs: O(N) time where N = total entries visited, O(D) stack space (iterative Stack)

#include "filesystem/dir_walker.hpp"

#include <algorithm>
#include <chrono>
#include <system_error>

#include "dsa/stack.hpp"
#include "filesystem/path_utils.hpp"

namespace compressx::filesystem {

namespace {

int64_t to_unix_seconds(const std::filesystem::file_time_type& ft) {
    using namespace std::chrono;
    const auto sctp = time_point_cast<system_clock::duration>(
        ft - std::filesystem::file_time_type::clock::now() + system_clock::now());
    return duration_cast<seconds>(sctp.time_since_epoch()).count();
}

std::string to_forward_slashes(const std::filesystem::path& p) {
    std::string s = p.generic_u8string();
    return s;
}

} // namespace

bool walk_inputs(const std::vector<std::filesystem::path>& inputs,
                 std::vector<DiscoveredEntry>& out_entries,
                 std::string* err) {
    out_entries.clear();
    std::error_code ec;

    struct StackItem {
        std::filesystem::path disk_path;
        std::filesystem::path base_dir;
    };

    compressx::dsa::Stack<StackItem> stack;

    for (const auto& input : inputs) {
        if (!std::filesystem::exists(input, ec) || ec) {
            if (err) *err = "Input path does not exist: " + input.string();
            return false;
        }
        const std::filesystem::path abs_in = std::filesystem::weakly_canonical(input, ec);
        const std::filesystem::path base = abs_in.has_parent_path() ? abs_in.parent_path() : abs_in;

        if (std::filesystem::is_regular_file(input, ec)) {
            DiscoveredEntry entry;
            entry.disk_path = input;
            entry.archive_path = to_forward_slashes(input.filename());
            entry.is_dir = false;
            entry.size = std::filesystem::file_size(input, ec);
            entry.mtime = to_unix_seconds(std::filesystem::last_write_time(input, ec));
            if (!is_safe_relative_path(entry.archive_path)) {
                if (err) *err = "Unsafe archive path: " + entry.archive_path;
                return false;
            }
            out_entries.push_back(std::move(entry));
        } else if (std::filesystem::is_directory(input, ec)) {
            stack.push(StackItem{abs_in, base});
        }
    }

    while (!stack.empty()) {
        StackItem current = std::move(stack.top());
        stack.pop();

        std::vector<std::filesystem::directory_entry> children;
        for (const auto& de : std::filesystem::directory_iterator(current.disk_path, ec)) {
            if (ec) {
                if (err) *err = "Failed to iterate directory: " + current.disk_path.string();
                return false;
            }
            children.push_back(de);
        }

        if (children.empty()) {
            std::filesystem::path rel = std::filesystem::relative(current.disk_path, current.base_dir, ec);
            std::string arc_path = to_forward_slashes(rel);
            if (!arc_path.empty() && arc_path.back() != '/') {
                arc_path.push_back('/');
            }
            if (!is_safe_relative_path(arc_path)) {
                if (err) *err = "Unsafe directory path: " + arc_path;
                return false;
            }
            DiscoveredEntry dir_entry;
            dir_entry.disk_path = current.disk_path;
            dir_entry.archive_path = std::move(arc_path);
            dir_entry.is_dir = true;
            dir_entry.size = 0;
            dir_entry.mtime = to_unix_seconds(std::filesystem::last_write_time(current.disk_path, ec));
            out_entries.push_back(std::move(dir_entry));
            continue;
        }

        // Sort for deterministic traversal order; push in reverse so first pops first
        std::sort(children.begin(), children.end(), [](const auto& a, const auto& b) {
            return a.path().filename() < b.path().filename();
        });

        for (auto it = children.rbegin(); it != children.rend(); ++it) {
            if (it->is_directory(ec)) {
                stack.push(StackItem{it->path(), current.base_dir});
            } else if (it->is_regular_file(ec)) {
                std::filesystem::path rel = std::filesystem::relative(it->path(), current.base_dir, ec);
                std::string arc_path = to_forward_slashes(rel);
                if (!is_safe_relative_path(arc_path)) {
                    if (err) *err = "Unsafe archive path: " + arc_path;
                    return false;
                }
                DiscoveredEntry file_entry;
                file_entry.disk_path = it->path();
                file_entry.archive_path = std::move(arc_path);
                file_entry.is_dir = false;
                file_entry.size = it->file_size(ec);
                file_entry.mtime = to_unix_seconds(it->last_write_time(ec));
                out_entries.push_back(std::move(file_entry));
            }
        }
    }

    return true;
}

} // namespace compressx::filesystem
