// Complexity:
// - write_archive: O(N + total_bytes / P) parallel block compression with ordered output

#include "archive/archive_writer.hpp"

#include <algorithm>
#include <chrono>
#include <deque>
#include <fstream>
#include <future>
#include <memory>

#include "algorithms/huffman.hpp"
#include "algorithms/icompressor.hpp"
#include "algorithms/lz77.hpp"
#include "algorithms/rle.hpp"
#include "algorithms/store.hpp"
#include "archive/binary_io.hpp"
#include "core/file_analyzer.hpp"
#include "filesystem/dir_walker.hpp"
#include "integrity/crc32.hpp"
#include "performance/thread_pool.hpp"

namespace compressx::archive {

namespace {

std::unique_ptr<compressx::algorithms::ICompressor> make_compressor(uint8_t algo_id) {
    switch (algo_id) {
        case 0: return std::make_unique<compressx::algorithms::StoreCompressor>();
        case 1: return std::make_unique<compressx::algorithms::RleCompressor>();
        case 2: return std::make_unique<compressx::algorithms::HuffmanCompressor>();
        case 3: return std::make_unique<compressx::algorithms::Lz77Compressor>();
        default: return nullptr;
    }
}

uint32_t compute_footer_crc(uint64_t index_offset, const std::array<uint8_t, 4>& magic) {
    uint8_t buf[12];
    for (int i = 0; i < 8; ++i) {
        buf[i] = static_cast<uint8_t>((index_offset >> (i * 8)) & 0xFFu);
    }
    for (int i = 0; i < 4; ++i) {
        buf[8 + i] = magic[i];
    }
    return compressx::integrity::crc32(buf, sizeof(buf));
}

bool compute_file_crc_and_hint(const std::filesystem::path& path,
                               uint32_t& out_crc,
                               core::AnalysisResult& out_hint) {
    std::ifstream in(path, std::ios::binary);
    if (!in) return false;
    std::vector<uint8_t> buf(65536);
    uint32_t crc = 0;
    bool first_chunk = true;
    while (in) {
        in.read(reinterpret_cast<char*>(buf.data()), static_cast<std::streamsize>(buf.size()));
        const auto got = static_cast<std::size_t>(in.gcount());
        if (got > 0) {
            if (first_chunk) {
                out_hint = core::FileAnalyzer::analyze(buf.data(), got);
                first_chunk = false;
            }
            crc = compressx::integrity::crc32(buf.data(), got, crc);
        }
    }
    out_crc = crc;
    return true;
}

struct BlockWorkResult {
    bool ok = false;
    uint32_t file_id = 0;
    uint32_t block_id = 0;
    uint8_t algo_id = 0;
    uint32_t orig_size = 0;
    uint32_t crc32 = 0;
    double entropy = 0.0;
    double selection_ms = 0.0;
    std::string explanation;
    std::vector<uint8_t> payload;
};

} // namespace

ArchiveWriter::ArchiveWriter(uint8_t algo_id, uint32_t block_size, std::size_t num_threads)
    : algo_id_(algo_id),
      block_size_(block_size == 0 ? kDefaultBlockSize : block_size),
      num_threads_(num_threads) {}

ArchiveWriter::ArchiveWriter(core::CompressionMode mode, uint32_t block_size, std::size_t num_threads)
    : adaptive_mode_(mode),
      block_size_(block_size == 0 ? kDefaultBlockSize : block_size),
      num_threads_(num_threads) {}

bool ArchiveWriter::write_archive(const std::filesystem::path& out_path,
                                  const std::vector<std::filesystem::path>& inputs,
                                  std::string* err,
                                  performance::MetricsCollector* metrics,
                                  ProgressCallback progress) const {
    const auto t_start = std::chrono::steady_clock::now();

    if (!adaptive_mode_.has_value() && !make_compressor(algo_id_)) {
        if (err) *err = "Unsupported algorithm ID";
        return false;
    }

    std::vector<compressx::filesystem::DiscoveredEntry> entries;
    if (!compressx::filesystem::walk_inputs(inputs, entries, err)) {
        return false;
    }

    std::vector<FileEntry> file_table;
    std::vector<core::AnalysisResult> file_hints(entries.size());
    file_table.reserve(entries.size());
    uint64_t total_blocks = 0;
    uint64_t total_input_bytes = 0;

    for (std::size_t i = 0; i < entries.size(); ++i) {
        const auto& e = entries[i];
        if (e.archive_path.size() > 65535u) {
            if (err) *err = "Archive path exceeds 65535 bytes: " + e.archive_path;
            return false;
        }
        FileEntry fe;
        fe.file_id = static_cast<uint32_t>(i);
        fe.path = e.archive_path;
        fe.orig_size = e.is_dir ? 0 : e.size;
        fe.mtime = e.mtime;
        fe.file_crc32 = 0;

        if (!e.is_dir && e.size > 0) {
            if (!compute_file_crc_and_hint(e.disk_path, fe.file_crc32, file_hints[i])) {
                if (err) *err = "Failed to read input file for CRC: " + e.disk_path.string();
                return false;
            }
            total_blocks += (e.size + block_size_ - 1) / block_size_;
            total_input_bytes += e.size;
        }
        file_table.push_back(std::move(fe));
    }

    std::ofstream out(out_path, std::ios::binary | std::ios::trunc);
    if (!out) {
        if (err) *err = "Failed to open output archive: " + out_path.string();
        return false;
    }

    // 1. Header
    const bool has_recovery = (protection_ != integrity::ProtectionLevel::Standard) && (total_blocks > 0);
    out.write(reinterpret_cast<const char*>(kHeaderMagic.data()), 4);
    io::write_u16_le(out, kFormatVersion);
    io::write_u16_le(out, has_recovery ? 0x0001u : 0x0000u);
    io::write_u32_le(out, static_cast<uint32_t>(file_table.size()));
    io::write_u64_le(out, total_blocks);

    // 2. File Table
    for (const auto& fe : file_table) {
        io::write_u32_le(out, fe.file_id);
        io::write_u16_le(out, static_cast<uint16_t>(fe.path.size()));
        out.write(fe.path.data(), static_cast<std::streamsize>(fe.path.size()));
        io::write_u64_le(out, fe.orig_size);
        io::write_i64_le(out, fe.mtime);
        io::write_u32_le(out, fe.file_crc32);
    }

    // 3. Parallel Block Compression with Ordered Writing
    performance::ThreadPool pool(num_threads_);
    const std::size_t max_in_flight = pool.thread_count() * 2;
    std::deque<std::future<BlockWorkResult>> pending;
    std::vector<BlockIndexEntry> block_index;
    block_index.reserve(static_cast<std::size_t>(total_blocks));
    std::vector<std::vector<uint8_t>> recovery_payloads;
    if (has_recovery) {
        recovery_payloads.reserve(static_cast<std::size_t>(total_blocks));
    }

    uint64_t bytes_written_orig = 0;
    auto flush_one = [&]() -> bool {
        BlockWorkResult res = pending.front().get();
        pending.pop_front();
        if (!res.ok) {
            if (err) *err = "Block compression failed";
            return false;
        }
        const uint64_t offset = static_cast<uint64_t>(out.tellp());
        io::write_u32_le(out, res.file_id);
        io::write_u32_le(out, res.block_id);
        io::write_u8(out, res.algo_id);
        io::write_u8(out, 0);
        io::write_u32_le(out, res.orig_size);
        io::write_u32_le(out, static_cast<uint32_t>(res.payload.size()));
        io::write_u32_le(out, res.crc32);
        if (!res.payload.empty()) {
            out.write(reinterpret_cast<const char*>(res.payload.data()),
                      static_cast<std::streamsize>(res.payload.size()));
        }
        block_index.push_back(BlockIndexEntry{
            res.file_id,
            res.block_id,
            offset,
            static_cast<uint32_t>(res.payload.size())
        });
        if (has_recovery) {
            recovery_payloads.push_back(res.payload);
        }
        bytes_written_orig += res.orig_size;
        if (metrics) {
            performance::BlockMetric bm;
            bm.file_id = res.file_id;
            bm.block_id = res.block_id;
            bm.algo_id = res.algo_id;
            bm.orig_size = res.orig_size;
            bm.comp_size = static_cast<uint32_t>(res.payload.size());
            bm.entropy = res.entropy;
            bm.explanation = res.explanation;
            metrics->record_block_detail(bm, res.selection_ms);
        }
        if (progress) {
            const std::string& cur_name = file_table[res.file_id].path;
            if (!progress(bytes_written_orig, total_input_bytes, cur_name)) {
                if (err) *err = "Operation cancelled";
                return false;
            }
        }
        return true;
    };

    for (std::size_t i = 0; i < entries.size(); ++i) {
        const auto& e = entries[i];
        if (e.is_dir || e.size == 0) continue;

        std::ifstream in(e.disk_path, std::ios::binary);
        if (!in) {
            if (err) *err = "Failed to open input file: " + e.disk_path.string();
            return false;
        }

        uint32_t block_id = 0;
        uint64_t remaining = e.size;
        while (remaining > 0) {
            const auto to_read = static_cast<std::size_t>(std::min<uint64_t>(remaining, block_size_));
            auto raw = std::make_shared<std::vector<uint8_t>>(to_read);
            in.read(reinterpret_cast<char*>(raw->data()), static_cast<std::streamsize>(to_read));
            if (static_cast<std::size_t>(in.gcount()) != to_read) {
                if (err) *err = "Unexpected EOF reading: " + e.disk_path.string();
                return false;
            }

            const uint32_t fid = static_cast<uint32_t>(i);
            const uint32_t bid = block_id;
            const auto mode_opt = adaptive_mode_;
            const uint8_t fixed_algo = algo_id_;
            const core::AnalysisResult hint = file_hints[i];

            pending.push_back(pool.submit([raw, fid, bid, mode_opt, fixed_algo, hint]() -> BlockWorkResult {
                BlockWorkResult r;
                r.file_id = fid;
                r.block_id = bid;
                r.orig_size = static_cast<uint32_t>(raw->size());
                r.crc32 = compressx::integrity::crc32(raw->data(), raw->size());
                r.entropy = core::FileAnalyzer::analyze(raw->data(), raw->size()).shannon_entropy;

                if (mode_opt.has_value()) {
                    auto dec = core::AdaptiveSelector::select_and_compress(
                        raw->data(), raw->size(), *mode_opt, hint);
                    r.algo_id = dec.algo_id;
                    r.payload = std::move(dec.payload);
                    r.selection_ms = dec.selection_ms;
                    r.explanation = std::move(dec.explanation);
                    r.ok = true;
                } else {
                    auto comp = make_compressor(fixed_algo);
                    r.algo_id = fixed_algo;
                    r.explanation = "Fixed algorithm mode";
                    r.ok = comp && comp->compress(raw->data(), raw->size(), r.payload);
                }
                return r;
            }));

            while (pending.size() >= max_in_flight) {
                if (!flush_one()) return false;
            }

            ++block_id;
            remaining -= to_read;
        }
    }

    while (!pending.empty()) {
        if (!flush_one()) return false;
    }

    // 4. Block Index
    const uint64_t index_offset = static_cast<uint64_t>(out.tellp());
    for (const auto& bi : block_index) {
        io::write_u32_le(out, bi.file_id);
        io::write_u32_le(out, bi.block_id);
        io::write_u64_le(out, bi.offset);
        io::write_u32_le(out, bi.comp_size);
    }

    // 5. Optional Recovery Section
    if (has_recovery) {
        integrity::RecoverySection sec;
        if (!integrity::RecoveryManager::build_section(recovery_payloads, protection_, sec)) {
            if (err) *err = "Failed to build Reed-Solomon recovery section";
            return false;
        }
        std::vector<uint8_t> sec_bytes;
        integrity::RecoveryManager::serialize(sec, sec_bytes);
        io::write_u32_le(out, integrity::RecoveryManager::kRecoveryTypeReedSolomon);
        io::write_u64_le(out, static_cast<uint64_t>(sec_bytes.size()));
        if (!sec_bytes.empty()) {
            out.write(reinterpret_cast<const char*>(sec_bytes.data()),
                      static_cast<std::streamsize>(sec_bytes.size()));
        }
    }

    // 6. Footer
    const uint32_t footer_crc = compute_footer_crc(index_offset, kFooterMagic);
    io::write_u64_le(out, index_offset);
    out.write(reinterpret_cast<const char*>(kFooterMagic.data()), 4);
    io::write_u32_le(out, footer_crc);

    const uint64_t total_comp_bytes = static_cast<uint64_t>(out.tellp());
    if (!out) {
        if (err) *err = "I/O error writing archive: " + out_path.string();
        return false;
    }

    if (metrics) {
        const auto t_end = std::chrono::steady_clock::now();
        metrics->total_input_bytes = total_input_bytes;
        metrics->total_compressed_bytes = total_comp_bytes;
        metrics->compress_ms = std::chrono::duration<double, std::milli>(t_end - t_start).count();
        metrics->threads_used = pool.thread_count();
    }
    return true;
}

} // namespace compressx::archive
