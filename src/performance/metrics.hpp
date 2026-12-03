#pragma once

// Complexity:
// - MetricsCollector methods: O(1) time per block, O(B) space for per-block explanations

#include <array>
#include <cstdint>
#include <string>
#include <vector>

namespace compressx::performance {

struct BlockMetric {
    uint32_t file_id = 0;
    uint32_t block_id = 0;
    uint8_t algo_id = 0;
    uint32_t orig_size = 0;
    uint32_t comp_size = 0;
    double entropy = 0.0;
    std::string explanation;
};

struct MetricsCollector {
    uint64_t total_input_bytes = 0;
    uint64_t total_compressed_bytes = 0;
    double compress_ms = 0.0;
    double decompress_ms = 0.0;
    double selection_overhead_ms = 0.0;
    std::array<uint64_t, 4> algo_block_counts{}; // 0=Store, 1=RLE, 2=Huffman, 3=LZ77
    std::size_t threads_used = 1;
    std::vector<BlockMetric> block_metrics;

    void record_block(uint8_t algo_id, double sel_ms) {
        if (algo_id < algo_block_counts.size()) {
            ++algo_block_counts[algo_id];
        }
        selection_overhead_ms += sel_ms;
    }

    void record_block_detail(const BlockMetric& bm, double sel_ms) {
        record_block(bm.algo_id, sel_ms);
        block_metrics.push_back(bm);
    }

    double average_entropy() const noexcept {
        if (block_metrics.empty()) return 0.0;
        double sum = 0.0;
        for (const auto& bm : block_metrics) sum += bm.entropy;
        return sum / static_cast<double>(block_metrics.size());
    }

    double compression_ratio() const noexcept;
    double compress_throughput_mbps() const noexcept;
    double decompress_throughput_mbps() const noexcept;
    std::string format_report() const;
};

} // namespace compressx::performance
