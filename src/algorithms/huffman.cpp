// Complexity:
// - compress: O(n + k log k) where n = input size, k <= 256; O(n) space
// - decompress: O(m + 2^15) where m = output size, O(1) per symbol via table lookup

#include "algorithms/huffman.hpp"

#include <algorithm>
#include <array>
#include <vector>

#include "dsa/min_heap.hpp"
#include "dsa/tree.hpp"

namespace compressx::algorithms {

namespace {

struct HuffEntry {
    uint64_t freq = 0;
    uint16_t min_sym = 0;
    int symbol = -1; // >= 0 for leaf
};

using HuffNode = compressx::dsa::BinaryTreeNode<HuffEntry>;

struct HuffNodeCmp {
    bool operator()(const HuffNode* a, const HuffNode* b) const noexcept {
        if (a->value.freq != b->value.freq) {
            return a->value.freq < b->value.freq;
        }
        return a->value.min_sym < b->value.min_sym;
    }
};

void compute_depths(const HuffNode* node, int depth, std::array<uint8_t, 256>& lengths) {
    if (!node) return;
    if (node->is_leaf()) {
        lengths[static_cast<std::size_t>(node->value.symbol)] = static_cast<uint8_t>(depth == 0 ? 1 : depth);
        return;
    }
    compute_depths(node->left, depth + 1, lengths);
    compute_depths(node->right, depth + 1, lengths);
}

void enforce_max_length(std::array<uint8_t, 256>& lengths, int max_len) {
    int current_max = 0;
    for (uint8_t l : lengths) {
        if (l > current_max) current_max = l;
    }
    if (current_max <= max_len) return;

    for (uint8_t& l : lengths) {
        if (l > max_len) l = static_cast<uint8_t>(max_len);
    }

    const uint32_t target = 1u << max_len;
    uint32_t kraft = 0;
    for (uint8_t l : lengths) {
        if (l > 0) {
            kraft += 1u << (max_len - l);
        }
    }

    // Reduce Kraft sum if > target by lengthening shorter codes
    while (kraft > target) {
        int best_sym = -1;
        uint8_t best_len = 0;
        for (int s = 0; s < 256; ++s) {
            if (lengths[s] > 0 && lengths[s] < max_len && lengths[s] > best_len) {
                best_len = lengths[s];
                best_sym = s;
            }
        }
        if (best_sym < 0) break;
        lengths[best_sym] += 1;
        kraft -= 1u << (max_len - lengths[best_sym]);
    }

    // Reclaim unused Kraft capacity if < target by shortening longer codes
    while (kraft < target) {
        const uint32_t slack = target - kraft;
        int best_sym = -1;
        for (int s = 0; s < 256; ++s) {
            if (lengths[s] > 1) {
                const uint32_t gain = 1u << (max_len - lengths[s]);
                if (gain <= slack) {
                    best_sym = s;
                    break;
                }
            }
        }
        if (best_sym < 0) break;
        kraft += 1u << (max_len - lengths[best_sym]);
        lengths[best_sym] -= 1;
    }
}

struct SymLen {
    uint8_t sym;
    uint8_t len;
};

void assign_canonical_codes(const std::vector<SymLen>& entries, std::array<uint16_t, 256>& codes) {
    codes.fill(0);
    uint16_t code = 0;
    uint8_t prev_len = 0;
    for (const auto& e : entries) {
        if (prev_len == 0) {
            code = 0;
        } else {
            code = static_cast<uint16_t>((code + 1) << (e.len - prev_len));
        }
        codes[e.sym] = code;
        prev_len = e.len;
    }
}

void write_u16_le(std::vector<uint8_t>& out, uint16_t v) {
    out.push_back(static_cast<uint8_t>(v & 0xFF));
    out.push_back(static_cast<uint8_t>((v >> 8) & 0xFF));
}

void write_u64_le(std::vector<uint8_t>& out, uint64_t v) {
    for (int i = 0; i < 8; ++i) {
        out.push_back(static_cast<uint8_t>((v >> (i * 8)) & 0xFF));
    }
}

uint16_t read_u16_le(const uint8_t* p) {
    return static_cast<uint16_t>(p[0]) | (static_cast<uint16_t>(p[1]) << 8);
}

uint64_t read_u64_le(const uint8_t* p) {
    uint64_t v = 0;
    for (int i = 0; i < 8; ++i) {
        v |= static_cast<uint64_t>(p[i]) << (i * 8);
    }
    return v;
}

} // namespace

bool HuffmanCompressor::compress(const uint8_t* data, std::size_t size, std::vector<uint8_t>& out) const {
    if (size > 0 && data == nullptr) return false;
    out.clear();
    if (size == 0) return true;

    std::array<uint64_t, 256> freq{};
    for (std::size_t i = 0; i < size; ++i) {
        ++freq[data[i]];
    }

    compressx::dsa::MinHeap<HuffNode*, HuffNodeCmp> heap;
    for (int s = 0; s < 256; ++s) {
        if (freq[s] > 0) {
            heap.push(new HuffNode(HuffEntry{freq[s], static_cast<uint16_t>(s), s}));
        }
    }

    while (heap.size() > 1) {
        HuffNode* left = heap.extract_min();
        HuffNode* right = heap.extract_min();
        const uint64_t sum = left->value.freq + right->value.freq;
        const uint16_t min_sym = std::min(left->value.min_sym, right->value.min_sym);
        heap.push(new HuffNode(HuffEntry{sum, min_sym, -1}, left, right));
    }

    HuffNode* root = heap.extract_min();
    std::array<uint8_t, 256> lengths{};
    compute_depths(root, 0, lengths);
    compressx::dsa::destroy_tree(root);

    enforce_max_length(lengths, kMaxCodeLength);

    std::vector<SymLen> entries;
    for (int s = 0; s < 256; ++s) {
        if (lengths[s] > 0) {
            entries.push_back(SymLen{static_cast<uint8_t>(s), lengths[s]});
        }
    }
    std::sort(entries.begin(), entries.end(), [](const SymLen& a, const SymLen& b) {
        if (a.len != b.len) return a.len < b.len;
        return a.sym < b.sym;
    });

    std::array<uint16_t, 256> codes{};
    assign_canonical_codes(entries, codes);

    write_u64_le(out, static_cast<uint64_t>(size));
    write_u16_le(out, static_cast<uint16_t>(entries.size()));
    for (const auto& e : entries) {
        out.push_back(e.sym);
        out.push_back(e.len);
    }

    uint64_t bit_buf = 0;
    int bit_count = 0;
    for (std::size_t i = 0; i < size; ++i) {
        const uint8_t sym = data[i];
        const uint8_t len = lengths[sym];
        bit_buf = (bit_buf << len) | codes[sym];
        bit_count += len;
        while (bit_count >= 8) {
            bit_count -= 8;
            out.push_back(static_cast<uint8_t>((bit_buf >> bit_count) & 0xFF));
        }
        bit_buf &= (bit_count == 0 ? 0ULL : ((1ULL << bit_count) - 1));
    }
    if (bit_count > 0) {
        out.push_back(static_cast<uint8_t>((bit_buf << (8 - bit_count)) & 0xFF));
    }

    return true;
}

bool HuffmanCompressor::decompress(const uint8_t* data, std::size_t size, std::vector<uint8_t>& out) const {
    if (size > 0 && data == nullptr) return false;
    out.clear();
    if (size == 0) return true;

    if (size < 10) return false;
    const uint64_t orig_size = read_u64_le(data);
    const uint16_t num_entries = read_u16_le(data + 8);
    if (num_entries == 0 || num_entries > 256) return false;

    const std::size_t header_size = 10 + static_cast<std::size_t>(num_entries) * 2;
    if (size < header_size) return false;

    std::vector<SymLen> entries;
    entries.reserve(num_entries);
    for (uint16_t i = 0; i < num_entries; ++i) {
        const uint8_t sym = data[10 + i * 2];
        const uint8_t len = data[10 + i * 2 + 1];
        if (len == 0 || len > kMaxCodeLength) return false;
        entries.push_back(SymLen{sym, len});
    }

    std::array<uint16_t, 256> codes{};
    assign_canonical_codes(entries, codes);

    struct DecodeEntry {
        uint8_t sym = 0;
        uint8_t len = 0;
    };
    std::vector<DecodeEntry> table(1u << kMaxCodeLength);
    for (const auto& e : entries) {
        const uint32_t shift = static_cast<uint32_t>(kMaxCodeLength - e.len);
        const uint32_t base = static_cast<uint32_t>(codes[e.sym]) << shift;
        const uint32_t count = 1u << shift;
        for (uint32_t j = 0; j < count; ++j) {
            table[base + j] = DecodeEntry{e.sym, e.len};
        }
    }

    out.reserve(static_cast<std::size_t>(orig_size));
    uint64_t bit_buf = 0;
    int bit_count = 0;
    std::size_t pos = header_size;

    for (uint64_t decoded = 0; decoded < orig_size; ++decoded) {
        while (bit_count <= 24 && pos < size) {
            bit_buf = (bit_buf << 8) | data[pos++];
            bit_count += 8;
        }
        if (bit_count == 0) return false;

        const uint32_t peek15 = (bit_count >= kMaxCodeLength)
            ? static_cast<uint32_t>((bit_buf >> (bit_count - kMaxCodeLength)) & 0x7FFF)
            : static_cast<uint32_t>((bit_buf << (kMaxCodeLength - bit_count)) & 0x7FFF);

        const DecodeEntry entry = table[peek15];
        if (entry.len == 0 || entry.len > bit_count) return false;

        out.push_back(entry.sym);
        bit_count -= entry.len;
        bit_buf &= (bit_count == 0 ? 0ULL : ((1ULL << bit_count) - 1));
    }

    return true;
}

} // namespace compressx::algorithms
