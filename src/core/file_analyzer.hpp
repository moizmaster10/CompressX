#pragma once

// Complexity:
// - analyze: O(min(n, sample_size)) time, O(1) space (256-entry histogram)

#include <array>
#include <cstddef>
#include <cstdint>
#include <string>

namespace compressx::core {

struct AnalysisResult {
    std::array<uint32_t, 256> histogram{};
    std::size_t sample_bytes = 0;
    double shannon_entropy = 0.0;   // bits per byte [0.0, 8.0]
    double repetition_score = 0.0;  // adjacent-byte match ratio [0.0, 1.0]
    bool already_compressed = false;
    std::string detected_format = "raw";
};

class FileAnalyzer {
public:
    static constexpr std::size_t kDefaultSampleSize = 4096;
    static constexpr double kHighEntropyThreshold = 7.5;

    static AnalysisResult analyze(const uint8_t* data,
                                  std::size_t size,
                                  std::size_t max_sample = kDefaultSampleSize);
};

} // namespace compressx::core
