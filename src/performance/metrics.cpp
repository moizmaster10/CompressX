// Complexity:
// - MetricsCollector: O(1) time, O(1) space

#include "performance/metrics.hpp"

#include <iomanip>
#include <sstream>

namespace compressx::performance {

double MetricsCollector::compression_ratio() const noexcept {
    if (total_input_bytes == 0) return 1.0;
    return static_cast<double>(total_compressed_bytes) / static_cast<double>(total_input_bytes);
}

double MetricsCollector::compress_throughput_mbps() const noexcept {
    if (compress_ms <= 0.0) return 0.0;
    const double mb = static_cast<double>(total_input_bytes) / (1024.0 * 1024.0);
    return mb / (compress_ms / 1000.0);
}

double MetricsCollector::decompress_throughput_mbps() const noexcept {
    if (decompress_ms <= 0.0) return 0.0;
    const double mb = static_cast<double>(total_input_bytes) / (1024.0 * 1024.0);
    return mb / (decompress_ms / 1000.0);
}

std::string MetricsCollector::format_report() const {
    std::ostringstream oss;
    oss << std::fixed << std::setprecision(2)
        << "Input bytes:          " << total_input_bytes << "\n"
        << "Compressed bytes:     " << total_compressed_bytes << "\n"
        << "Compression ratio:    " << (compression_ratio() * 100.0) << "%\n"
        << "Threads used:         " << threads_used << "\n"
        << "Compress time:        " << compress_ms << " ms (" << compress_throughput_mbps() << " MB/s)\n"
        << "Decompress time:      " << decompress_ms << " ms (" << decompress_throughput_mbps() << " MB/s)\n"
        << "Selection overhead:   " << selection_overhead_ms << " ms (cumulative across threads)\n"
        << "Block distribution:   Store=" << algo_block_counts[0]
        << " RLE=" << algo_block_counts[1]
        << " Huffman=" << algo_block_counts[2]
        << " LZ77=" << algo_block_counts[3] << "\n";
    return oss.str();
}

} // namespace compressx::performance
