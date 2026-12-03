// Complexity:
// - Lz77Compressor (hash-chain): O(n * D) worst-case, ~O(n) typical (D=64, W=65535)
// - Lz77LinkedListCompressor (LinkedList window): O(n * W) worst-case (W=4096)
// - decompress: O(m) time where m = uncompressed size

#include "algorithms/lz77.hpp"

#include <algorithm>
#include <array>
#include <cstring>
#include <vector>

#include "dsa/linked_list.hpp"

namespace compressx::algorithms {

namespace {

constexpr std::size_t kHashSize = 65536;
constexpr int32_t kInvalidPos = -1;

inline uint16_t hash4(const uint8_t* p) noexcept {
    const uint32_t v = static_cast<uint32_t>(p[0]) |
                       (static_cast<uint32_t>(p[1]) << 8) |
                       (static_cast<uint32_t>(p[2]) << 16) |
                       (static_cast<uint32_t>(p[3]) << 24);
    return static_cast<uint16_t>((v * 2654435761u) >> 16);
}

void write_u64_le(std::vector<uint8_t>& out, uint64_t v) {
    for (int i = 0; i < 8; ++i) {
        out.push_back(static_cast<uint8_t>((v >> (i * 8)) & 0xFF));
    }
}

uint64_t read_u64_le(const uint8_t* p) {
    uint64_t v = 0;
    for (int i = 0; i < 8; ++i) {
        v |= static_cast<uint64_t>(p[i]) << (i * 8);
    }
    return v;
}

class TokenWriter {
public:
    explicit TokenWriter(std::vector<uint8_t>& out) : out_(out) {}

    void emit_literal(uint8_t b) {
        ensure_flag_byte();
        ++token_count_;
        out_.push_back(b);
    }

    void emit_match(uint16_t dist, uint16_t len) {
        ensure_flag_byte();
        out_[flag_idx_] |= static_cast<uint8_t>(1u << token_count_);
        ++token_count_;
        const uint16_t dist_m1 = static_cast<uint16_t>(dist - 1);
        out_.push_back(static_cast<uint8_t>(dist_m1 & 0xFF));
        out_.push_back(static_cast<uint8_t>((dist_m1 >> 8) & 0xFF));
        out_.push_back(static_cast<uint8_t>(len - 4));
    }

private:
    std::vector<uint8_t>& out_;
    std::size_t flag_idx_ = 0;
    int token_count_ = 8;

    void ensure_flag_byte() {
        if (token_count_ == 8) {
            flag_idx_ = out_.size();
            out_.push_back(0);
            token_count_ = 0;
        }
    }
};

bool decode_lz77_stream(const uint8_t* data, std::size_t size, std::vector<uint8_t>& out) {
    if (size > 0 && data == nullptr) return false;
    out.clear();
    if (size == 0) return true;

    if (size < 8) return false;
    const uint64_t orig_size = read_u64_le(data);
    out.reserve(static_cast<std::size_t>(orig_size));

    std::size_t pos = 8;
    while (out.size() < orig_size) {
        if (pos >= size) return false;
        const uint8_t flags = data[pos++];

        for (int bit = 0; bit < 8 && out.size() < orig_size; ++bit) {
            if ((flags & (1u << bit)) == 0) {
                if (pos >= size) return false;
                out.push_back(data[pos++]);
            } else {
                if (pos + 3 > size) return false;
                const uint16_t dist = static_cast<uint16_t>(
                    static_cast<uint16_t>(data[pos]) | (static_cast<uint16_t>(data[pos + 1]) << 8)) + 1;
                const std::size_t len = static_cast<std::size_t>(data[pos + 2]) + 4;
                pos += 3;

                if (dist == 0 || dist > out.size() || out.size() + len > orig_size) {
                    return false;
                }
                const std::size_t match_start = out.size() - dist;
                for (std::size_t k = 0; k < len; ++k) {
                    out.push_back(out[match_start + k]);
                }
            }
        }
    }
    return true;
}

} // namespace

bool Lz77Compressor::compress(const uint8_t* data, std::size_t size, std::vector<uint8_t>& out) const {
    if (size > 0 && data == nullptr) return false;
    out.clear();
    if (size == 0) return true;

    write_u64_le(out, static_cast<uint64_t>(size));
    TokenWriter writer(out);

    std::vector<int32_t> head(kHashSize, kInvalidPos);
    std::vector<int32_t> prev(kWindowSize + 1, kInvalidPos);

    auto insert_pos = [&](std::size_t p) {
        if (p + kMinMatch <= size) {
            const uint16_t h = hash4(data + p);
            prev[p % (kWindowSize + 1)] = head[h];
            head[h] = static_cast<int32_t>(p);
        }
    };

    std::size_t i = 0;
    while (i < size) {
        std::size_t best_len = 0;
        std::size_t best_dist = 0;

        if (i + kMinMatch <= size) {
            const uint16_t h = hash4(data + i);
            int32_t cur = head[h];
            std::size_t depth = 0;
            const std::size_t max_len = std::min(kMaxMatch, size - i);

            while (cur != kInvalidPos && depth < kMaxChainDepth) {
                const std::size_t cur_pos = static_cast<std::size_t>(cur);
                const std::size_t dist = i - cur_pos;
                if (dist == 0 || dist > kWindowSize) break;

                if (data[cur_pos] == data[i] &&
                    (best_len < kMinMatch || data[cur_pos + best_len] == data[i + best_len])) {
                    std::size_t len = 0;
                    while (len < max_len && data[cur_pos + len] == data[i + len]) {
                        ++len;
                    }
                    if (len >= kMinMatch && len > best_len) {
                        best_len = len;
                        best_dist = dist;
                        if (best_len == max_len) break;
                    }
                }
                cur = prev[cur_pos % (kWindowSize + 1)];
                ++depth;
            }
        }

        if (best_len >= kMinMatch) {
            writer.emit_match(static_cast<uint16_t>(best_dist), static_cast<uint16_t>(best_len));
            for (std::size_t k = 0; k < best_len; ++k) {
                insert_pos(i + k);
            }
            i += best_len;
        } else {
            writer.emit_literal(data[i]);
            insert_pos(i);
            ++i;
        }
    }
    return true;
}

bool Lz77Compressor::decompress(const uint8_t* data, std::size_t size, std::vector<uint8_t>& out) const {
    return decode_lz77_stream(data, size, out);
}

bool Lz77LinkedListCompressor::compress(const uint8_t* data, std::size_t size, std::vector<uint8_t>& out) const {
    if (size > 0 && data == nullptr) return false;
    out.clear();
    if (size == 0) return true;

    write_u64_le(out, static_cast<uint64_t>(size));
    TokenWriter writer(out);

    compressx::dsa::LinkedList<std::size_t> window;

    auto push_window = [&](std::size_t p) {
        window.push_back(p);
        while (!window.empty() && p - window.front() >= kWindowSize) {
            window.pop_front();
        }
    };

    std::size_t i = 0;
    while (i < size) {
        std::size_t best_len = 0;
        std::size_t best_dist = 0;

        if (i + kMinMatch <= size) {
            const std::size_t max_len = std::min(kMaxMatch, size - i);
            for (auto* node = window.tail(); node != nullptr; node = node->prev) {
                const std::size_t cur_pos = node->value;
                const std::size_t dist = i - cur_pos;
                if (dist == 0 || dist > kWindowSize) break;

                if (data[cur_pos] == data[i]) {
                    std::size_t len = 0;
                    while (len < max_len && data[cur_pos + len] == data[i + len]) {
                        ++len;
                    }
                    if (len >= kMinMatch && len > best_len) {
                        best_len = len;
                        best_dist = dist;
                        if (best_len == max_len) break;
                    }
                }
            }
        }

        if (best_len >= kMinMatch) {
            writer.emit_match(static_cast<uint16_t>(best_dist), static_cast<uint16_t>(best_len));
            for (std::size_t k = 0; k < best_len; ++k) {
                push_window(i + k);
            }
            i += best_len;
        } else {
            writer.emit_literal(data[i]);
            push_window(i);
            ++i;
        }
    }
    return true;
}

bool Lz77LinkedListCompressor::decompress(const uint8_t* data, std::size_t size, std::vector<uint8_t>& out) const {
    return decode_lz77_stream(data, size, out);
}

} // namespace compressx::algorithms
