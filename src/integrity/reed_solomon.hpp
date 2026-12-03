#pragma once

// Complexity:
// - encode: O(k * m * shard_size) time, O(m * shard_size) output space
// - reconstruct: O(k^3 + k^2 * shard_size) time, O(k^2) matrix space

#include <cstddef>
#include <cstdint>
#include <vector>

namespace compressx::integrity {

class ReedSolomon {
public:
    /// Encodes `k` equal-length data shards into `m` parity shards over GF(2^8).
    /// Requires k >= 1, m >= 1, k + m <= 255, and all data shards of equal size.
    static bool encode(const std::vector<const uint8_t*>& data_shards,
                       std::size_t shard_size,
                       std::size_t m,
                       std::vector<std::vector<uint8_t>>& parity_shards);

    /// Reconstructs missing data shards in-place given `k + m` total shards
    /// (first `k` are data, next `m` are parity) and `present` flags.
    /// Returns false if fewer than `k` shards are present or parameters are invalid.
    static bool reconstruct(std::vector<std::vector<uint8_t>>& shards,
                            const std::vector<bool>& present,
                            std::size_t k,
                            std::size_t m);
};

} // namespace compressx::integrity
