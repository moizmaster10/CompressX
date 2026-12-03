#pragma once

// Complexity:
// - build_groups: O(B * m * shard_size) where B = total blocks
// - recover_group: O(k^3 + k * shard_size)

#include <cstdint>
#include <string>
#include <vector>

namespace compressx::integrity {

enum class ProtectionLevel : uint8_t {
    Standard = 0,  // 0% overhead
    Protected = 1, // ~5% overhead (1 parity per 20 data blocks)
    Maximum = 2    // ~15% overhead (3 parity per 20 data blocks)
};

struct RecoveryGroup {
    uint64_t start_block_idx = 0;
    uint16_t k = 0;
    uint16_t m = 0;
    uint32_t shard_size = 0;
    std::vector<std::vector<uint8_t>> parity_shards;
};

struct RecoverySection {
    ProtectionLevel level = ProtectionLevel::Standard;
    std::vector<RecoveryGroup> groups;

    bool empty() const noexcept {
        return level == ProtectionLevel::Standard || groups.empty();
    }
};

struct RecoveryReport {
    uint64_t recovered_blocks = 0;
    uint64_t unrecoverable_blocks = 0;
    std::vector<std::string> affected_files;

    void add_affected_file(const std::string& path) {
        for (const auto& f : affected_files) {
            if (f == path) return;
        }
        affected_files.push_back(path);
    }
};

class RecoveryManager {
public:
    static constexpr uint32_t kRecoveryTypeReedSolomon = 1;
    static constexpr uint16_t kMaxGroupDataBlocks = 20;

    static uint16_t parity_count_for(uint16_t k, ProtectionLevel level) noexcept;

    /// Builds Reed-Solomon parity groups over ordered block payloads.
    static bool build_section(const std::vector<std::vector<uint8_t>>& block_payloads,
                              ProtectionLevel level,
                              RecoverySection& out_section);

    /// Serializes `section` into a byte buffer (excluding outer type/size).
    static void serialize(const RecoverySection& section, std::vector<uint8_t>& out_bytes);

    /// Deserializes `section` from `data[0..size)`.
    static bool deserialize(const uint8_t* data, std::size_t size, RecoverySection& out_section);

    /// Attempts to recover missing/corrupt data shards in `group`.
    /// `data_payloads` has size `group.k`; `present` has size `group.k`.
    static bool recover_group(const RecoveryGroup& group,
                              std::vector<std::vector<uint8_t>>& data_payloads,
                              const std::vector<bool>& present);
};

} // namespace compressx::integrity
