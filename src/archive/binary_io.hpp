#pragma once

// Complexity:
// - All explicit little-endian read/write primitives: O(1) time, O(1) space

#include <cstdint>
#include <istream>
#include <ostream>

namespace compressx::archive::io {

inline bool write_u8(std::ostream& os, uint8_t v) {
    os.put(static_cast<char>(v));
    return static_cast<bool>(os);
}

inline bool write_u16_le(std::ostream& os, uint16_t v) {
    const uint8_t buf[2] = {
        static_cast<uint8_t>(v & 0xFFu),
        static_cast<uint8_t>((v >> 8) & 0xFFu),
    };
    os.write(reinterpret_cast<const char*>(buf), 2);
    return static_cast<bool>(os);
}

inline bool write_u32_le(std::ostream& os, uint32_t v) {
    const uint8_t buf[4] = {
        static_cast<uint8_t>(v & 0xFFu),
        static_cast<uint8_t>((v >> 8) & 0xFFu),
        static_cast<uint8_t>((v >> 16) & 0xFFu),
        static_cast<uint8_t>((v >> 24) & 0xFFu),
    };
    os.write(reinterpret_cast<const char*>(buf), 4);
    return static_cast<bool>(os);
}

inline bool write_u64_le(std::ostream& os, uint64_t v) {
    uint8_t buf[8];
    for (int i = 0; i < 8; ++i) {
        buf[i] = static_cast<uint8_t>((v >> (i * 8)) & 0xFFu);
    }
    os.write(reinterpret_cast<const char*>(buf), 8);
    return static_cast<bool>(os);
}

inline bool write_i64_le(std::ostream& os, int64_t v) {
    return write_u64_le(os, static_cast<uint64_t>(v));
}

inline bool read_u8(std::istream& is, uint8_t& v) {
    char c = 0;
    if (!is.get(c)) return false;
    v = static_cast<uint8_t>(c);
    return true;
}

inline bool read_u16_le(std::istream& is, uint16_t& v) {
    uint8_t buf[2];
    if (!is.read(reinterpret_cast<char*>(buf), 2)) return false;
    v = static_cast<uint16_t>(buf[0]) | (static_cast<uint16_t>(buf[1]) << 8);
    return true;
}

inline bool read_u32_le(std::istream& is, uint32_t& v) {
    uint8_t buf[4];
    if (!is.read(reinterpret_cast<char*>(buf), 4)) return false;
    v = static_cast<uint32_t>(buf[0]) |
        (static_cast<uint32_t>(buf[1]) << 8) |
        (static_cast<uint32_t>(buf[2]) << 16) |
        (static_cast<uint32_t>(buf[3]) << 24);
    return true;
}

inline bool read_u64_le(std::istream& is, uint64_t& v) {
    uint8_t buf[8];
    if (!is.read(reinterpret_cast<char*>(buf), 8)) return false;
    v = 0;
    for (int i = 0; i < 8; ++i) {
        v |= static_cast<uint64_t>(buf[i]) << (i * 8);
    }
    return true;
}

inline bool read_i64_le(std::istream& is, int64_t& v) {
    uint64_t u = 0;
    if (!read_u64_le(is, u)) return false;
    v = static_cast<int64_t>(u);
    return true;
}

} // namespace compressx::archive::io
