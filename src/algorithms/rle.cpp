// Complexity:
// - compress: O(n) time, O(n) worst-case output space
// - decompress: O(m) time where m is uncompressed size, O(m) output space

#include "algorithms/rle.hpp"

#include <algorithm>

namespace compressx::algorithms {

bool RleCompressor::compress(const uint8_t* data, std::size_t size, std::vector<uint8_t>& out) const {
    if (size > 0 && data == nullptr) return false;
    out.clear();
    if (size == 0) return true;

    std::size_t i = 0;
    while (i < size) {
        // Check for a run of at least 3 identical bytes
        std::size_t run = 1;
        while (i + run < size && run < 130 && data[i + run] == data[i]) {
            ++run;
        }
        if (run >= 3) {
            out.push_back(static_cast<uint8_t>(128 + (run - 3)));
            out.push_back(data[i]);
            i += run;
            continue;
        }

        // Otherwise collect a literal run (up to 128 bytes)
        std::size_t lit_start = i;
        std::size_t lit_len = 0;
        while (i < size && lit_len < 128) {
            // Stop literal run if a repeat run of >= 3 starts here
            if (i + 2 < size && data[i] == data[i + 1] && data[i] == data[i + 2]) {
                break;
            }
            ++i;
            ++lit_len;
        }
        out.push_back(static_cast<uint8_t>(lit_len - 1));
        out.insert(out.end(), data + lit_start, data + lit_start + lit_len);
    }
    return true;
}

bool RleCompressor::decompress(const uint8_t* data, std::size_t size, std::vector<uint8_t>& out) const {
    if (size > 0 && data == nullptr) return false;
    out.clear();
    if (size == 0) return true;

    std::size_t i = 0;
    while (i < size) {
        const uint8_t ctrl = data[i++];
        if (ctrl < 128) {
            const std::size_t lit_len = static_cast<std::size_t>(ctrl) + 1;
            if (i + lit_len > size) return false;
            out.insert(out.end(), data + i, data + i + lit_len);
            i += lit_len;
        } else {
            const std::size_t run_len = static_cast<std::size_t>(ctrl - 128) + 3;
            if (i >= size) return false;
            const uint8_t val = data[i++];
            out.insert(out.end(), run_len, val);
        }
    }
    return true;
}

} // namespace compressx::algorithms
