#pragma once

// Complexity:
// - Interface only; see concrete implementations for time and space bounds.

#include <cstddef>
#include <cstdint>
#include <vector>

namespace compressx::algorithms {

class ICompressor {
public:
    virtual ~ICompressor() = default;

    virtual uint8_t algo_id() const noexcept = 0;
    virtual const char* name() const noexcept = 0;

    virtual bool compress(const uint8_t* data, std::size_t size, std::vector<uint8_t>& out) const = 0;
    virtual bool decompress(const uint8_t* data, std::size_t size, std::vector<uint8_t>& out) const = 0;

    bool compress(const std::vector<uint8_t>& in, std::vector<uint8_t>& out) const {
        return compress(in.data(), in.size(), out);
    }

    bool decompress(const std::vector<uint8_t>& in, std::vector<uint8_t>& out) const {
        return decompress(in.data(), in.size(), out);
    }
};

} // namespace compressx::algorithms
