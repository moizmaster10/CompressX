#pragma once

// Complexity:
// - compress: O(n + k log k) where n = input size, k <= 256 alphabet size; O(n) space
// - decompress: O(m + 2^15) where m = output size (O(1) per symbol via 15-bit lookup table)

#include "algorithms/icompressor.hpp"

namespace compressx::algorithms {

class HuffmanCompressor final : public ICompressor {
public:
    static constexpr int kMaxCodeLength = 15;

    uint8_t algo_id() const noexcept override { return 2; }
    const char* name() const noexcept override { return "Huffman"; }

    bool compress(const uint8_t* data, std::size_t size, std::vector<uint8_t>& out) const override;
    bool decompress(const uint8_t* data, std::size_t size, std::vector<uint8_t>& out) const override;
};

} // namespace compressx::algorithms
