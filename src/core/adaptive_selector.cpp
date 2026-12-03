// Complexity:
// - select_and_compress: O(k * C(n)) where k in {0, 2, 3} depending on CompressionMode & entropy

#include "core/adaptive_selector.hpp"

#include <chrono>
#include <iomanip>
#include <memory>
#include <sstream>

#include "algorithms/huffman.hpp"
#include "algorithms/icompressor.hpp"
#include "algorithms/lz77.hpp"
#include "algorithms/rle.hpp"
#include "algorithms/store.hpp"

namespace compressx::core {

namespace {

std::unique_ptr<compressx::algorithms::ICompressor> make_algo(uint8_t algo_id) {
    switch (algo_id) {
        case 0: return std::make_unique<compressx::algorithms::StoreCompressor>();
        case 1: return std::make_unique<compressx::algorithms::RleCompressor>();
        case 2: return std::make_unique<compressx::algorithms::HuffmanCompressor>();
        case 3: return std::make_unique<compressx::algorithms::Lz77Compressor>();
        default: return nullptr;
    }
}

const char* algo_name(uint8_t algo_id) {
    switch (algo_id) {
        case 0: return "Store";
        case 1: return "RLE";
        case 2: return "Huffman";
        case 3: return "LZ77";
        default: return "Unknown";
    }
}

const char* mode_name(CompressionMode mode) {
    switch (mode) {
        case CompressionMode::Quick: return "Quick";
        case CompressionMode::Balanced: return "Balanced";
        case CompressionMode::Max: return "Max";
    }
    return "Unknown";
}

} // namespace

SelectionDecision AdaptiveSelector::select_and_compress(const uint8_t* data,
                                                          std::size_t size,
                                                          CompressionMode mode,
                                                          const AnalysisResult& file_hint) {
    const auto t0 = std::chrono::steady_clock::now();
    SelectionDecision decision;

    if (data == nullptr || size == 0) {
        decision.algo_id = 0;
        decision.explanation = "empty block -> Store";
        return decision;
    }

    const AnalysisResult blk = FileAnalyzer::analyze(data, size);

    // Quick / Balanced skip check for already-compressed or high-entropy blocks
    if (mode == CompressionMode::Quick &&
        (blk.already_compressed || (file_hint.already_compressed && blk.shannon_entropy > FileAnalyzer::kHighEntropyThreshold))) {
        decision.algo_id = 0;
        decision.payload.assign(data, data + size);
        const auto t1 = std::chrono::steady_clock::now();
        decision.selection_ms = std::chrono::duration<double, std::milli>(t1 - t0).count();

        std::ostringstream oss;
        oss << std::fixed << std::setprecision(2)
            << "mode=Quick fmt=" << (file_hint.already_compressed ? file_hint.detected_format : blk.detected_format)
            << " entropy=" << blk.shannon_entropy
            << " rep=" << blk.repetition_score
            << " -> skipped to Store";
        decision.explanation = oss.str();
        return decision;
    }

    if (mode == CompressionMode::Balanced &&
        file_hint.already_compressed && blk.shannon_entropy > FileAnalyzer::kHighEntropyThreshold) {
        decision.algo_id = 0;
        decision.payload.assign(data, data + size);
        const auto t1 = std::chrono::steady_clock::now();
        decision.selection_ms = std::chrono::duration<double, std::milli>(t1 - t0).count();

        std::ostringstream oss;
        oss << std::fixed << std::setprecision(2)
            << "mode=Balanced fmt=" << file_hint.detected_format
            << " entropy=" << blk.shannon_entropy
            << " -> skipped to Store";
        decision.explanation = oss.str();
        return decision;
    }

    std::vector<uint8_t> candidates;
    if (mode == CompressionMode::Quick) {
        if (blk.repetition_score > 0.45) {
            candidates = {1, 3}; // RLE, LZ77
        } else {
            candidates = {3, 2}; // LZ77, Huffman
        }
    } else {
        // Balanced (3 candidates) and Max (all non-Store + Store baseline)
        candidates = {1, 2, 3};
    }

    uint8_t best_algo = 0;
    std::vector<uint8_t> best_payload;
    std::size_t best_size = size;

    std::ostringstream tried_ss;
    for (std::size_t idx = 0; idx < candidates.size(); ++idx) {
        const uint8_t cid = candidates[idx];
        auto comp = make_algo(cid);
        std::vector<uint8_t> buf;
        if (comp && comp->compress(data, size, buf)) {
            if (idx > 0) tried_ss << ",";
            tried_ss << algo_name(cid) << ":" << buf.size() << "B";
            if (buf.size() < best_size) {
                best_size = buf.size();
                best_algo = cid;
                best_payload = std::move(buf);
            }
        }
    }

    const double gain = 1.0 - (static_cast<double>(best_size) / static_cast<double>(size));
    std::ostringstream exp;
    exp << std::fixed << std::setprecision(2)
        << "mode=" << mode_name(mode)
        << " entropy=" << blk.shannon_entropy
        << " rep=" << blk.repetition_score
        << " tried=[" << tried_ss.str() << "]";

    if (best_algo == 0 || gain < kMinGainThreshold) {
        decision.algo_id = 0;
        decision.payload.assign(data, data + size);
        exp << " gain=" << (gain * 100.0) << "% < 3.0% -> Store";
    } else {
        decision.algo_id = best_algo;
        decision.payload = std::move(best_payload);
        exp << " chose=" << algo_name(best_algo) << " (gain=" << (gain * 100.0) << "%)";
    }

    const auto t1 = std::chrono::steady_clock::now();
    decision.selection_ms = std::chrono::duration<double, std::milli>(t1 - t0).count();
    decision.explanation = exp.str();
    return decision;
}

} // namespace compressx::core
