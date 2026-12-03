#pragma once

// Complexity:
// - compress: O(n) time, O(n) worst-case output space
// - decompress: O(m) time where m is uncompressed size, O(m) output space

#include "algorithms/icompressor.hpp"

namespace compressx::algorithms {

class RleCompressor final : public ICompressor {
public:
    uint8_t algo_id() const noexcept override { return 1; }
    const char* name() const noexcept override { return "RLE"; }

    bool compress(const uint8_t* data, std::size_t size, std::vector<uint8_t>& out) const override;
    bool decompress(const uint8_t* data, std::size_t size, std::vector<uint8_t>& out) const override;
};

} // namespace compressx::algorithms
