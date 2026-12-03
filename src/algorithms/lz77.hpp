#pragma once

// Complexity:
// - Lz77Compressor (hash-chain): O(n * D) worst-case, ~O(n) typical where D = max chain depth (64);
//   O(W) auxiliary space (W = 64KB window)
// - Lz77LinkedListCompressor (LinkedList window): O(n * W) worst-case for comparison; O(W) space
// - decompress: O(m) time where m = uncompressed size

#include "algorithms/icompressor.hpp"

namespace compressx::algorithms {

class Lz77Compressor final : public ICompressor {
public:
    static constexpr std::size_t kWindowSize = 65535;
    static constexpr std::size_t kMinMatch = 4;
    static constexpr std::size_t kMaxMatch = 259;
    static constexpr std::size_t kMaxChainDepth = 64;

    uint8_t algo_id() const noexcept override { return 3; }
    const char* name() const noexcept override { return "LZ77"; }

    bool compress(const uint8_t* data, std::size_t size, std::vector<uint8_t>& out) const override;
    bool decompress(const uint8_t* data, std::size_t size, std::vector<uint8_t>& out) const override;
};

class Lz77LinkedListCompressor final : public ICompressor {
public:
    static constexpr std::size_t kWindowSize = 4096;
    static constexpr std::size_t kMinMatch = 4;
    static constexpr std::size_t kMaxMatch = 259;

    uint8_t algo_id() const noexcept override { return 3; }
    const char* name() const noexcept override { return "LZ77-LinkedList"; }

    bool compress(const uint8_t* data, std::size_t size, std::vector<uint8_t>& out) const override;
    bool decompress(const uint8_t* data, std::size_t size, std::vector<uint8_t>& out) const override;
};

} // namespace compressx::algorithms
