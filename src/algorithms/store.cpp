// Complexity:
// - compress / decompress: O(n) time, O(n) output space

#include "algorithms/store.hpp"

namespace compressx::algorithms {

bool StoreCompressor::compress(const uint8_t* data, std::size_t size, std::vector<uint8_t>& out) const {
    if (size > 0 && data == nullptr) return false;
    out.assign(data, data + size);
    return true;
}

bool StoreCompressor::decompress(const uint8_t* data, std::size_t size, std::vector<uint8_t>& out) const {
    if (size > 0 && data == nullptr) return false;
    out.assign(data, data + size);
    return true;
}

} // namespace compressx::algorithms
