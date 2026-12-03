#pragma once

// Complexity:
// - crc32: O(n) time (slice-by-8 processes 8 bytes per iteration), O(1) space (8KB static table)

#include <cstddef>
#include <cstdint>

namespace compressx::integrity {

/// Computes IEEE 802.3 CRC-32 using slice-by-8 lookup tables.
/// Pass previous CRC as `seed` for incremental computation.
uint32_t crc32(const uint8_t* data, std::size_t length, uint32_t seed = 0) noexcept;

} // namespace compressx::integrity
