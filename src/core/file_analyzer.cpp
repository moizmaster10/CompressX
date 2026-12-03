// Complexity:
// - analyze: O(min(n, max_sample)) time, O(1) space

#include "core/file_analyzer.hpp"

#include <algorithm>
#include <cmath>

namespace compressx::core {

namespace {

bool starts_with(const uint8_t* data, std::size_t size, const uint8_t* magic, std::size_t mlen) {
    if (size < mlen) return false;
    for (std::size_t i = 0; i < mlen; ++i) {
        if (data[i] != magic[i]) return false;
    }
    return true;
}

const char* detect_magic_format(const uint8_t* data, std::size_t size) {
    static constexpr uint8_t kPk[] = {0x50, 0x4B, 0x03, 0x04};
    static constexpr uint8_t kPng[] = {0x89, 0x50, 0x4E, 0x47, 0x0D, 0x0A, 0x1A, 0x0A};
    static constexpr uint8_t kJpeg[] = {0xFF, 0xD8, 0xFF};
    static constexpr uint8_t kGzip[] = {0x1F, 0x8B};
    static constexpr uint8_t kZstd[] = {0x28, 0xB5, 0x2F, 0xFD};
    static constexpr uint8_t k7z[] = {0x37, 0x7A, 0xBC, 0xAF, 0x27, 0x1C};

    if (starts_with(data, size, kPk, sizeof(kPk))) return "PK/ZIP";
    if (starts_with(data, size, kPng, sizeof(kPng))) return "PNG";
    if (starts_with(data, size, kJpeg, sizeof(kJpeg))) return "JPEG";
    if (starts_with(data, size, kGzip, sizeof(kGzip))) return "GZIP";
    if (starts_with(data, size, kZstd, sizeof(kZstd))) return "ZSTD";
    if (starts_with(data, size, k7z, sizeof(k7z))) return "7Z";
    return nullptr;
}

} // namespace

AnalysisResult FileAnalyzer::analyze(const uint8_t* data,
                                     std::size_t size,
                                     std::size_t max_sample) {
    AnalysisResult res;
    if (data == nullptr || size == 0) {
        return res;
    }

    const std::size_t n = std::min(size, max_sample);
    res.sample_bytes = n;

    std::size_t adjacent_matches = 0;
    for (std::size_t i = 0; i < n; ++i) {
        ++res.histogram[data[i]];
        if (i > 0 && data[i] == data[i - 1]) {
            ++adjacent_matches;
        }
    }

    if (n > 1) {
        res.repetition_score = static_cast<double>(adjacent_matches) / static_cast<double>(n - 1);
    }

    double entropy = 0.0;
    const double dn = static_cast<double>(n);
    for (uint32_t count : res.histogram) {
        if (count == 0) continue;
        const double p = static_cast<double>(count) / dn;
        entropy -= p * std::log2(p);
    }
    res.shannon_entropy = entropy;

    const char* magic = detect_magic_format(data, n);
    if (magic != nullptr) {
        res.detected_format = magic;
        res.already_compressed = true;
    } else if (entropy > kHighEntropyThreshold) {
        res.detected_format = "high-entropy";
        res.already_compressed = true;
    } else {
        res.detected_format = "raw";
        res.already_compressed = false;
    }

    return res;
}

} // namespace compressx::core
