#pragma once

// Complexity:
// - select_and_compress: O(k * C(n)) where k <= 3 candidates, C(n) = candidate compression cost

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

#include "core/file_analyzer.hpp"

namespace compressx::core {

enum class CompressionMode {
    Quick,
    Balanced,
    Max
};

struct SelectionDecision {
    uint8_t algo_id = 0; // 0=Store, 1=RLE, 2=Huffman, 3=LZ77
    std::vector<uint8_t> payload;
    std::string explanation;
    double selection_ms = 0.0;
};

class AdaptiveSelector {
public:
    static constexpr double kMinGainThreshold = 0.03; // 3% minimum gain

    static SelectionDecision select_and_compress(const uint8_t* data,
                                                 std::size_t size,
                                                 CompressionMode mode,
                                                 const AnalysisResult& file_hint);
};

} // namespace compressx::core
