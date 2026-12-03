// Complexity:
// - build_section: O(B * m * shard_size)
// - recover_group: O(k^3 + k * shard_size)

#include "integrity/recovery_manager.hpp"

#include <algorithm>

#include "integrity/reed_solomon.hpp"

namespace compressx::integrity {

namespace {

void push_u16_le(std::vector<uint8_t>& out, uint16_t v) {
    out.push_back(static_cast<uint8_t>(v & 0xFFu));
    out.push_back(static_cast<uint8_t>((v >> 8) & 0xFFu));
}

void push_u32_le(std::vector<uint8_t>& out, uint32_t v) {
    for (int i = 0; i < 4; ++i) {
        out.push_back(static_cast<uint8_t>((v >> (i * 8)) & 0xFFu));
    }
}

void push_u64_le(std::vector<uint8_t>& out, uint64_t v) {
    for (int i = 0; i < 8; ++i) {
        out.push_back(static_cast<uint8_t>((v >> (i * 8)) & 0xFFu));
    }
}

uint16_t pull_u16_le(const uint8_t* p) {
    return static_cast<uint16_t>(p[0]) | (static_cast<uint16_t>(p[1]) << 8);
}

uint32_t pull_u32_le(const uint8_t* p) {
    return static_cast<uint32_t>(p[0]) |
           (static_cast<uint32_t>(p[1]) << 8) |
           (static_cast<uint32_t>(p[2]) << 16) |
           (static_cast<uint32_t>(p[3]) << 24);
}

uint64_t pull_u64_le(const uint8_t* p) {
    uint64_t v = 0;
    for (int i = 0; i < 8; ++i) {
        v |= static_cast<uint64_t>(p[i]) << (i * 8);
    }
    return v;
}

} // namespace

uint16_t RecoveryManager::parity_count_for(uint16_t k, ProtectionLevel level) noexcept {
    if (k == 0 || level == ProtectionLevel::Standard) return 0;
    if (level == ProtectionLevel::Protected) {
        // ~5%: 1 parity per 20 data blocks (min 1)
        return std::max<uint16_t>(1, static_cast<uint16_t>((k + 19) / 20));
    }
    // Maximum ~15%: 3 parity per 20 data blocks (min 1)
    return std::max<uint16_t>(1, static_cast<uint16_t>((k * 3 + 19) / 20));
}

bool RecoveryManager::build_section(const std::vector<std::vector<uint8_t>>& block_payloads,
                                    ProtectionLevel level,
                                    RecoverySection& out_section) {
    out_section = RecoverySection{};
    out_section.level = level;
    if (level == ProtectionLevel::Standard || block_payloads.empty()) {
        return true;
    }

    const std::size_t total = block_payloads.size();
    std::size_t pos = 0;
    while (pos < total) {
        const uint16_t k = static_cast<uint16_t>(
            std::min<std::size_t>(kMaxGroupDataBlocks, total - pos));
        const uint16_t m = parity_count_for(k, level);

        uint32_t shard_size = 0;
        for (uint16_t i = 0; i < k; ++i) {
            shard_size = std::max<uint32_t>(
                shard_size, static_cast<uint32_t>(block_payloads[pos + i].size()));
        }

        std::vector<std::vector<uint8_t>> padded(k, std::vector<uint8_t>(shard_size, 0));
        std::vector<const uint8_t*> ptrs(k);
        for (uint16_t i = 0; i < k; ++i) {
            const auto& src = block_payloads[pos + i];
            std::copy(src.begin(), src.end(), padded[i].begin());
            ptrs[i] = padded[i].data();
        }

        RecoveryGroup grp;
        grp.start_block_idx = pos;
        grp.k = k;
        grp.m = m;
        grp.shard_size = shard_size;
        if (!ReedSolomon::encode(ptrs, shard_size, m, grp.parity_shards)) {
            return false;
        }
        out_section.groups.push_back(std::move(grp));
        pos += k;
    }
    return true;
}

void RecoveryManager::serialize(const RecoverySection& section, std::vector<uint8_t>& out_bytes) {
    out_bytes.clear();
    out_bytes.push_back(static_cast<uint8_t>(section.level));
    push_u32_le(out_bytes, static_cast<uint32_t>(section.groups.size()));

    for (const auto& g : section.groups) {
        push_u64_le(out_bytes, g.start_block_idx);
        push_u16_le(out_bytes, g.k);
        push_u16_le(out_bytes, g.m);
        push_u32_le(out_bytes, g.shard_size);
        for (const auto& p : g.parity_shards) {
            out_bytes.insert(out_bytes.end(), p.begin(), p.end());
        }
    }
}

bool RecoveryManager::deserialize(const uint8_t* data, std::size_t size, RecoverySection& out_section) {
    out_section = RecoverySection{};
    if (data == nullptr || size < 5) return false;

    const uint8_t lvl = data[0];
    if (lvl > 2) return false;
    out_section.level = static_cast<ProtectionLevel>(lvl);
    const uint32_t count = pull_u32_le(data + 1);
    std::size_t pos = 5;

    out_section.groups.reserve(count);
    for (uint32_t i = 0; i < count; ++i) {
        if (pos + 16 > size) return false;
        RecoveryGroup g;
        g.start_block_idx = pull_u64_le(data + pos);
        g.k = pull_u16_le(data + pos + 8);
        g.m = pull_u16_le(data + pos + 10);
        g.shard_size = pull_u32_le(data + pos + 12);
        pos += 16;

        const std::size_t needed = static_cast<std::size_t>(g.m) * static_cast<std::size_t>(g.shard_size);
        if (pos + needed > size) return false;

        g.parity_shards.resize(g.m);
        for (uint16_t p = 0; p < g.m; ++p) {
            g.parity_shards[p].assign(data + pos, data + pos + g.shard_size);
            pos += g.shard_size;
        }
        out_section.groups.push_back(std::move(g));
    }
    return pos == size;
}

bool RecoveryManager::recover_group(const RecoveryGroup& group,
                                    std::vector<std::vector<uint8_t>>& data_payloads,
                                    const std::vector<bool>& present) {
    if (data_payloads.size() != group.k || present.size() != group.k) return false;
    if (group.parity_shards.size() != group.m) return false;

    std::vector<std::vector<uint8_t>> shards(group.k + group.m);
    std::vector<bool> all_present(group.k + group.m, false);

    for (uint16_t i = 0; i < group.k; ++i) {
        all_present[i] = present[i];
        if (present[i]) {
            shards[i] = data_payloads[i];
            shards[i].resize(group.shard_size, 0);
        }
    }
    for (uint16_t p = 0; p < group.m; ++p) {
        all_present[group.k + p] = true;
        shards[group.k + p] = group.parity_shards[p];
    }

    if (!ReedSolomon::reconstruct(shards, all_present, group.k, group.m)) {
        return false;
    }

    for (uint16_t i = 0; i < group.k; ++i) {
        if (!present[i]) {
            data_payloads[i] = std::move(shards[i]);
        }
    }
    return true;
}

} // namespace compressx::integrity
