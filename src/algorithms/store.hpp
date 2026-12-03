#pragma once

// Complexity:
// - compress / decompress: O(n) time, O(n) output space

#include "algorithms/icompressor.hpp"

namespace compressx::algorithms {

class StoreCompressor final : public ICompressor {
public:
    uint8_t algo_id() const noexcept override { return 0; }
    const char* name() const noexcept override { return "Store"; }

    bool compress(const uint8_t* data, std::size_t size, std::vector<uint8_t>& out) const override;
    bool decompress(const uint8_t* data, std::size_t size, std::vector<uint8_t>& out) const override;
};

} // namespace compressx::algorithms
