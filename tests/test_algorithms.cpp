#include <gtest/gtest.h>

#include <cstdint>
#include <memory>
#include <random>
#include <string>
#include <vector>

#include "algorithms/huffman.hpp"
#include "algorithms/icompressor.hpp"
#include "algorithms/lz77.hpp"
#include "algorithms/rle.hpp"
#include "algorithms/store.hpp"

using namespace compressx::algorithms;

namespace {

void verify_round_trip(const ICompressor& comp, const std::vector<uint8_t>& input) {
    std::vector<uint8_t> compressed;
    ASSERT_TRUE(comp.compress(input, compressed)) << comp.name() << " compress failed";

    std::vector<uint8_t> decompressed;
    ASSERT_TRUE(comp.decompress(compressed, decompressed)) << comp.name() << " decompress failed";

    EXPECT_EQ(decompressed, input) << comp.name() << " round-trip mismatch";
}

std::vector<uint8_t> make_random_bytes(std::size_t n, uint32_t seed) {
    std::mt19937 rng(seed);
    std::uniform_int_distribution<int> dist(0, 255);
    std::vector<uint8_t> data(n);
    for (auto& b : data) {
        b = static_cast<uint8_t>(dist(rng));
    }
    return data;
}

std::vector<uint8_t> make_text_like(std::size_t n) {
    static const char* kPhrases[] = {
        "CompressX fast compression engine block header.\n",
        "The quick brown fox jumps over the lazy dog.\n",
        "Canonical Huffman coding with 15-bit length limit.\n",
        "LZ77 hash-chain sliding window match finder.\n"
    };
    std::vector<uint8_t> data;
    data.reserve(n);
    std::size_t idx = 0;
    while (data.size() < n) {
        const char* s = kPhrases[idx % 4];
        for (const char* p = s; *p && data.size() < n; ++p) {
            data.push_back(static_cast<uint8_t>(*p));
        }
        ++idx;
    }
    return data;
}

} // namespace

TEST(AlgorithmsTest, AllStandardRoundTrips) {
    std::vector<std::unique_ptr<ICompressor>> algos;
    algos.push_back(std::make_unique<StoreCompressor>());
    algos.push_back(std::make_unique<RleCompressor>());
    algos.push_back(std::make_unique<HuffmanCompressor>());
    algos.push_back(std::make_unique<Lz77Compressor>());

    const std::vector<uint8_t> empty_data;
    const std::vector<uint8_t> one_byte = {0x42};
    const std::vector<uint8_t> repeated(4096, 0xAA);
    const std::vector<uint8_t> random_data = make_random_bytes(8192, 12345);
    const std::vector<uint8_t> null_bytes(4096, 0x00);
    const std::vector<uint8_t> one_mb_text = make_text_like(1024 * 1024);

    for (const auto& algo : algos) {
        verify_round_trip(*algo, empty_data);
        verify_round_trip(*algo, one_byte);
        verify_round_trip(*algo, repeated);
        verify_round_trip(*algo, random_data);
        verify_round_trip(*algo, null_bytes);
        verify_round_trip(*algo, one_mb_text);
    }
}

TEST(AlgorithmsTest, Lz77LinkedListComparisonRoundTrips) {
    Lz77LinkedListCompressor ll_lz77;
    verify_round_trip(ll_lz77, {});
    verify_round_trip(ll_lz77, {0x42});
    verify_round_trip(ll_lz77, std::vector<uint8_t>(2048, 0xAA));
    verify_round_trip(ll_lz77, make_random_bytes(4096, 54321));
    verify_round_trip(ll_lz77, std::vector<uint8_t>(2048, 0x00));
    verify_round_trip(ll_lz77, make_text_like(32 * 1024));
}

TEST(AlgorithmsTest, CorruptInputRejectedGracefully) {
    RleCompressor rle;
    HuffmanCompressor huff;
    Lz77Compressor lz77;
    std::vector<uint8_t> out;

    const std::vector<uint8_t> bad = {0xFF, 0x01, 0x02};
    EXPECT_FALSE(rle.decompress(bad, out));
    EXPECT_FALSE(huff.decompress(bad, out));
    EXPECT_FALSE(lz77.decompress(bad, out));
}
