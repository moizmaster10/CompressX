// Complexity:
// - crc32: O(n) time (slice-by-8), O(1) auxiliary space (static 8x256 table)

#include "integrity/crc32.hpp"

#include <array>

namespace compressx::integrity {

namespace {

using CrcTables = std::array<std::array<uint32_t, 256>, 8>;

CrcTables build_tables() noexcept {
    CrcTables t{};
    constexpr uint32_t kPoly = 0xEDB88320u;
    for (uint32_t i = 0; i < 256; ++i) {
        uint32_t c = i;
        for (int k = 0; k < 8; ++k) {
            c = (c & 1u) ? (kPoly ^ (c >> 1)) : (c >> 1);
        }
        t[0][i] = c;
    }
    for (std::size_t slice = 1; slice < 8; ++slice) {
        for (std::size_t i = 0; i < 256; ++i) {
            t[slice][i] = (t[slice - 1][i] >> 8) ^ t[0][t[slice - 1][i] & 0xFFu];
        }
    }
    return t;
}

const CrcTables& get_tables() noexcept {
    static const CrcTables tables = build_tables();
    return tables;
}

} // namespace

uint32_t crc32(const uint8_t* data, std::size_t length, uint32_t seed) noexcept {
    if (length == 0 || data == nullptr) {
        return seed;
    }

    const auto& t = get_tables();
    uint32_t crc = ~seed;
    std::size_t i = 0;

    while (i + 8 <= length) {
        const uint32_t lo = static_cast<uint32_t>(data[i]) |
                            (static_cast<uint32_t>(data[i + 1]) << 8) |
                            (static_cast<uint32_t>(data[i + 2]) << 16) |
                            (static_cast<uint32_t>(data[i + 3]) << 24);
        const uint32_t hi = static_cast<uint32_t>(data[i + 4]) |
                            (static_cast<uint32_t>(data[i + 5]) << 8) |
                            (static_cast<uint32_t>(data[i + 6]) << 16) |
                            (static_cast<uint32_t>(data[i + 7]) << 24);

        const uint32_t one = crc ^ lo;
        crc = t[7][one & 0xFFu] ^
              t[6][(one >> 8) & 0xFFu] ^
              t[5][(one >> 16) & 0xFFu] ^
              t[4][(one >> 24) & 0xFFu] ^
              t[3][hi & 0xFFu] ^
              t[2][(hi >> 8) & 0xFFu] ^
              t[1][(hi >> 16) & 0xFFu] ^
              t[0][(hi >> 24) & 0xFFu];
        i += 8;
    }

    while (i < length) {
        crc = (crc >> 8) ^ t[0][(crc ^ data[i]) & 0xFFu];
        ++i;
    }

    return ~crc;
}

} // namespace compressx::integrity
