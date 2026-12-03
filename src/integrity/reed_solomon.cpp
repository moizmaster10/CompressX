// Complexity:
// - encode: O(k * m * shard_size) time over GF(2^8)
// - reconstruct: O(k^3 + k * k_missing * shard_size) time via Gaussian elimination in GF(2^8)

#include "integrity/reed_solomon.hpp"

#include <array>

namespace compressx::integrity {

namespace {

struct GfTables {
    std::array<uint8_t, 512> exp{};
    std::array<uint8_t, 256> log{};

    GfTables() noexcept {
        uint16_t x = 1;
        for (int i = 0; i < 255; ++i) {
            exp[i] = static_cast<uint8_t>(x);
            exp[i + 255] = static_cast<uint8_t>(x);
            log[x] = static_cast<uint8_t>(i);
            x <<= 1;
            if (x & 0x100u) {
                x ^= 0x11Du;
            }
        }
        log[0] = 0;
    }
};

const GfTables& gf() noexcept {
    static const GfTables tables;
    return tables;
}

inline uint8_t gf_mul(uint8_t a, uint8_t b) noexcept {
    if (a == 0 || b == 0) return 0;
    const auto& t = gf();
    return t.exp[static_cast<int>(t.log[a]) + static_cast<int>(t.log[b])];
}

inline uint8_t gf_inv(uint8_t a) noexcept {
    const auto& t = gf();
    return t.exp[255 - static_cast<int>(t.log[a])];
}

inline uint8_t gf_div(uint8_t a, uint8_t b) noexcept {
    if (a == 0) return 0;
    const auto& t = gf();
    return t.exp[static_cast<int>(t.log[a]) + 255 - static_cast<int>(t.log[b])];
}

// Cauchy matrix element for parity row i in [0, m) and data col j in [0, k):
// M[i][j] = 1 / (i ^ (m + j)). Since i < m and (m + j) >= m, i ^ (m + j) != 0.
inline uint8_t cauchy_coeff(std::size_t row, std::size_t col, std::size_t m) noexcept {
    return gf_inv(static_cast<uint8_t>(row ^ (m + col)));
}

bool invert_matrix(std::vector<std::vector<uint8_t>>& mat, std::size_t n) {
    std::vector<std::vector<uint8_t>> inv(n, std::vector<uint8_t>(n, 0));
    for (std::size_t i = 0; i < n; ++i) inv[i][i] = 1;

    for (std::size_t col = 0; col < n; ++col) {
        std::size_t pivot = col;
        while (pivot < n && mat[pivot][col] == 0) {
            ++pivot;
        }
        if (pivot == n) return false;

        if (pivot != col) {
            std::swap(mat[pivot], mat[col]);
            std::swap(inv[pivot], inv[col]);
        }

        const uint8_t scale = gf_inv(mat[col][col]);
        for (std::size_t j = 0; j < n; ++j) {
            mat[col][j] = gf_mul(mat[col][j], scale);
            inv[col][j] = gf_mul(inv[col][j], scale);
        }

        for (std::size_t r = 0; r < n; ++r) {
            if (r == col || mat[r][col] == 0) continue;
            const uint8_t factor = mat[r][col];
            for (std::size_t j = 0; j < n; ++j) {
                mat[r][j] ^= gf_mul(factor, mat[col][j]);
                inv[r][j] ^= gf_mul(factor, inv[col][j]);
            }
        }
    }

    mat = std::move(inv);
    return true;
}

} // namespace

bool ReedSolomon::encode(const std::vector<const uint8_t*>& data_shards,
                         std::size_t shard_size,
                         std::size_t m,
                         std::vector<std::vector<uint8_t>>& parity_shards) {
    const std::size_t k = data_shards.size();
    if (k == 0 || m == 0 || k + m > 255) return false;

    parity_shards.assign(m, std::vector<uint8_t>(shard_size, 0));
    if (shard_size == 0) return true;

    for (std::size_t j = 0; j < k; ++j) {
        if (data_shards[j] == nullptr) return false;
    }

    for (std::size_t p = 0; p < m; ++p) {
        auto& out = parity_shards[p];
        for (std::size_t j = 0; j < k; ++j) {
            const uint8_t coeff = cauchy_coeff(p, j, m);
            const uint8_t* src = data_shards[j];
            for (std::size_t b = 0; b < shard_size; ++b) {
                out[b] ^= gf_mul(coeff, src[b]);
            }
        }
    }
    return true;
}

bool ReedSolomon::reconstruct(std::vector<std::vector<uint8_t>>& shards,
                              const std::vector<bool>& present,
                              std::size_t k,
                              std::size_t m) {
    if (k == 0 || m == 0 || k + m > 255) return false;
    if (shards.size() != k + m || present.size() != k + m) return false;

    bool any_missing_data = false;
    for (std::size_t i = 0; i < k; ++i) {
        if (!present[i]) {
            any_missing_data = true;
            break;
        }
    }
    if (!any_missing_data) return true;

    std::vector<std::size_t> chosen_rows;
    chosen_rows.reserve(k);
    std::size_t shard_size = 0;
    for (std::size_t i = 0; i < k + m && chosen_rows.size() < k; ++i) {
        if (present[i]) {
            if (chosen_rows.empty()) {
                shard_size = shards[i].size();
            } else if (shards[i].size() != shard_size) {
                return false;
            }
            chosen_rows.push_back(i);
        }
    }
    if (chosen_rows.size() < k) return false;

    std::vector<std::vector<uint8_t>> submat(k, std::vector<uint8_t>(k, 0));
    for (std::size_t r = 0; r < k; ++r) {
        const std::size_t row_idx = chosen_rows[r];
        if (row_idx < k) {
            submat[r][row_idx] = 1;
        } else {
            const std::size_t p = row_idx - k;
            for (std::size_t c = 0; c < k; ++c) {
                submat[r][c] = cauchy_coeff(p, c, m);
            }
        }
    }

    if (!invert_matrix(submat, k)) return false;

    for (std::size_t target = 0; target < k; ++target) {
        if (present[target]) continue;
        shards[target].assign(shard_size, 0);
        for (std::size_t r = 0; r < k; ++r) {
            const uint8_t coeff = submat[target][r];
            if (coeff == 0) continue;
            const auto& src = shards[chosen_rows[r]];
            for (std::size_t b = 0; b < shard_size; ++b) {
                shards[target][b] ^= gf_mul(coeff, src[b]);
            }
        }
    }
    return true;
}

} // namespace compressx::integrity
