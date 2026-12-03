#pragma once

// Complexity:
// - write_archive: O(N + total_bytes / P) wall-clock with P threads, O(P * block_size) memory

#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <functional>
#include <optional>
#include <string>
#include <vector>

#include "archive/archive_index.hpp"
#include "core/adaptive_selector.hpp"
#include "integrity/recovery_manager.hpp"
#include "performance/metrics.hpp"

namespace compressx::archive {

/// Return false from callback to request cancellation.
using ProgressCallback = std::function<bool(uint64_t done_bytes,
                                            uint64_t total_bytes,
                                            const std::string& current_file)>;

class ArchiveWriter {
public:
    explicit ArchiveWriter(uint8_t algo_id = 3,
                           uint32_t block_size = kDefaultBlockSize,
                           std::size_t num_threads = 0);

    explicit ArchiveWriter(core::CompressionMode mode,
                           uint32_t block_size = kDefaultBlockSize,
                           std::size_t num_threads = 0);

    void set_protection(integrity::ProtectionLevel level) noexcept { protection_ = level; }

    bool write_archive(const std::filesystem::path& out_path,
                       const std::vector<std::filesystem::path>& inputs,
                       std::string* err = nullptr,
                       performance::MetricsCollector* metrics = nullptr,
                       ProgressCallback progress = nullptr) const;

private:
    uint8_t algo_id_ = 3;
    std::optional<core::CompressionMode> adaptive_mode_;
    uint32_t block_size_;
    std::size_t num_threads_;
    integrity::ProtectionLevel protection_ = integrity::ProtectionLevel::Standard;
};

} // namespace compressx::archive
