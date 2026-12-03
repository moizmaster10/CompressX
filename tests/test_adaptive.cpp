#include <gtest/gtest.h>

#include <cstdint>
#include <random>
#include <vector>

#include "core/adaptive_selector.hpp"
#include "core/file_analyzer.hpp"
#include "performance/metrics.hpp"
#include "performance/thread_pool.hpp"

using namespace compressx::core;
using namespace compressx::performance;

TEST(FileAnalyzerTest, DetectsMagicAndEntropy) {
    const std::vector<uint8_t> pk = {0x50, 0x4B, 0x03, 0x04, 0x14, 0x00};
    auto r1 = FileAnalyzer::analyze(pk.data(), pk.size());
    EXPECT_TRUE(r1.already_compressed);
    EXPECT_EQ(r1.detected_format, "PK/ZIP");

    const std::vector<uint8_t> rep(4096, 'A');
    auto r2 = FileAnalyzer::analyze(rep.data(), rep.size());
    EXPECT_FALSE(r2.already_compressed);
    EXPECT_DOUBLE_EQ(r2.shannon_entropy, 0.0);
    EXPECT_NEAR(r2.repetition_score, 1.0, 1e-6);

    std::mt19937 rng(99);
    std::uniform_int_distribution<int> dist(0, 255);
    std::vector<uint8_t> rnd(4096);
    for (auto& b : rnd) b = static_cast<uint8_t>(dist(rng));
    auto r3 = FileAnalyzer::analyze(rnd.data(), rnd.size());
    EXPECT_TRUE(r3.already_compressed);
    EXPECT_GT(r3.shannon_entropy, 7.5);
}

TEST(AdaptiveSelectorTest, QuickSkipsRandomAndCompressesRepetitive) {
    std::mt19937 rng(7);
    std::uniform_int_distribution<int> dist(0, 255);
    std::vector<uint8_t> rnd(8192);
    for (auto& b : rnd) b = static_cast<uint8_t>(dist(rng));

    AnalysisResult hint = FileAnalyzer::analyze(rnd.data(), rnd.size());
    auto d_rnd = AdaptiveSelector::select_and_compress(rnd.data(), rnd.size(), CompressionMode::Quick, hint);
    EXPECT_EQ(d_rnd.algo_id, 0);
    EXPECT_FALSE(d_rnd.explanation.empty());

    const std::vector<uint8_t> rep(8192, 'X');
    AnalysisResult rep_hint = FileAnalyzer::analyze(rep.data(), rep.size());
    auto d_rep = AdaptiveSelector::select_and_compress(rep.data(), rep.size(), CompressionMode::Quick, rep_hint);
    EXPECT_NE(d_rep.algo_id, 0);
    EXPECT_LT(d_rep.payload.size(), rep.size());
    EXPECT_FALSE(d_rep.explanation.empty());
}

TEST(ThreadPoolAndMetricsTest, ParallelTasksAndReport) {
    ThreadPool pool(2, 4);
    std::vector<std::future<int>> futs;
    for (int i = 0; i < 16; ++i) {
        futs.push_back(pool.submit([i] { return i * i; }));
    }
    for (int i = 0; i < 16; ++i) {
        EXPECT_EQ(futs[i].get(), i * i);
    }

    MetricsCollector m;
    m.total_input_bytes = 1024 * 1024;
    m.total_compressed_bytes = 512 * 1024;
    m.compress_ms = 100.0;
    m.decompress_ms = 50.0;
    m.record_block(3, 1.5);
    EXPECT_NEAR(m.compression_ratio(), 0.5, 1e-6);
    EXPECT_NEAR(m.compress_throughput_mbps(), 10.0, 1e-3);
    EXPECT_FALSE(m.format_report().empty());
}
