// Complexity:
// - open: O(F + B) time, O(F + B) space
// - extract / test_integrity: O(total_bytes) time, O(block_size) buffer space

#include "archive/archive_reader.hpp"

#include <algorithm>
#include <deque>
#include <future>
#include <memory>

#include "algorithms/huffman.hpp"
#include "algorithms/icompressor.hpp"
#include "algorithms/lz77.hpp"
#include "algorithms/rle.hpp"
#include "algorithms/store.hpp"
#include "archive/binary_io.hpp"
#include "filesystem/path_utils.hpp"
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

} // namespace

bool ArchiveReader::open(const std::filesystem::path& archive_path, std::string* err) {
    index_.clear();
    is_open_ = false;
    archive_path_ = archive_path;

    std::ifstream in(archive_path, std::ios::binary | std::ios::ate);
    if (!in) {
        if (err) *err = "Failed to open archive: " + archive_path.string();
        return false;
    }

    const auto file_size = static_cast<uint64_t>(in.tellg());
    if (file_size < 36u) { // 20-byte header + 16-byte footer
        if (err) *err = "Archive too small or truncated";
        return false;
    }

    // 1. Read & verify Footer
    in.seekg(static_cast<std::streamoff>(file_size - 16u), std::ios::beg);
    if (!io::read_u64_le(in, index_.footer.index_offset)) {
        if (err) *err = "Failed to read footer indexOffset";
        return false;
    }
    in.read(reinterpret_cast<char*>(index_.footer.magic.data()), 4);
    if (!in || index_.footer.magic != kFooterMagic) {
        if (err) *err = "Invalid archive footer magic";
        return false;
    }
    if (!io::read_u32_le(in, index_.footer.footer_crc32)) {
        if (err) *err = "Failed to read footer CRC";
        return false;
    }
    if (index_.footer.footer_crc32 != compute_footer_crc(index_.footer.index_offset, index_.footer.magic)) {
        if (err) *err = "Archive footer CRC mismatch";
        return false;
    }
    if (index_.footer.index_offset < 20u || index_.footer.index_offset > file_size - 16u) {
        if (err) *err = "Invalid block index offset";
        return false;
    }

    // 2. Read & verify Header
    in.seekg(0, std::ios::beg);
    in.read(reinterpret_cast<char*>(index_.header.magic.data()), 4);
    if (!in || index_.header.magic != kHeaderMagic) {
        if (err) *err = "Invalid archive header magic";
        return false;
    }
    if (!io::read_u16_le(in, index_.header.version) ||
        !io::read_u16_le(in, index_.header.flags) ||
        !io::read_u32_le(in, index_.header.file_count) ||
        !io::read_u64_le(in, index_.header.block_count)) {
        if (err) *err = "Failed to read archive header";
        return false;
    }
    if (index_.header.version != kFormatVersion) {
        if (err) *err = "Unsupported archive version";
        return false;
    }

    // 3. Read File Table
    index_.files.reserve(index_.header.file_count);
    for (uint32_t i = 0; i < index_.header.file_count; ++i) {
        FileEntry fe;
        uint16_t path_len = 0;
        if (!io::read_u32_le(in, fe.file_id) || !io::read_u16_le(in, path_len)) {
            if (err) *err = "Failed to read file table entry";
            return false;
        }
        if (path_len == 0) {
            if (err) *err = "Empty path in file table";
            return false;
        }
        fe.path.resize(path_len);
        if (!in.read(&fe.path[0], path_len)) {
            if (err) *err = "Truncated path in file table";
            return false;
        }
        if (!compressx::filesystem::is_safe_relative_path(fe.path)) {
            if (err) *err = "Unsafe path in archive: " + fe.path;
            return false;
        }
        if (!io::read_u64_le(in, fe.orig_size) ||
            !io::read_i64_le(in, fe.mtime) ||
            !io::read_u32_le(in, fe.file_crc32)) {
            if (err) *err = "Failed to read file metadata";
            return false;
        }
        index_.files.push_back(std::move(fe));
    }

    // 4. Read Block Index
    const uint64_t expected_index_bytes = index_.header.block_count * 20u;
    if (index_.footer.index_offset + expected_index_bytes > file_size - 16u) {
        if (err) *err = "Block index extends past footer";
        return false;
    }

    in.seekg(static_cast<std::streamoff>(index_.footer.index_offset), std::ios::beg);
    index_.blocks.reserve(static_cast<std::size_t>(index_.header.block_count));
    for (uint64_t i = 0; i < index_.header.block_count; ++i) {
        BlockIndexEntry bi;
        if (!io::read_u32_le(in, bi.file_id) ||
            !io::read_u32_le(in, bi.block_id) ||
            !io::read_u64_le(in, bi.offset) ||
            !io::read_u32_le(in, bi.comp_size)) {
            if (err) *err = "Failed to read block index entry";
            return false;
        }
        if (bi.offset < 20u || bi.offset + 22u + bi.comp_size > index_.footer.index_offset) {
            if (err) *err = "Block offset/size out of bounds";
            return false;
        }
        index_.blocks.push_back(bi);
    }

    // 5. Optional Recovery Section
    if ((index_.header.flags & 0x01u) != 0) {
        const uint64_t rec_start = index_.footer.index_offset + expected_index_bytes;
        const uint64_t rec_end = file_size - 16u;
        if (rec_start + 12u > rec_end) {
            if (err) *err = "Truncated recovery section header";
            return false;
        }
        in.seekg(static_cast<std::streamoff>(rec_start), std::ios::beg);
        uint32_t rec_type = 0;
        uint64_t rec_size = 0;
        if (!io::read_u32_le(in, rec_type) || !io::read_u64_le(in, rec_size)) {
            if (err) *err = "Failed to read recovery section header";
            return false;
        }
        if (rec_type != integrity::RecoveryManager::kRecoveryTypeReedSolomon ||
            rec_start + 12u + rec_size > rec_end) {
            if (err) *err = "Invalid recovery section type or size";
            return false;
        }
        std::vector<uint8_t> rec_bytes(static_cast<std::size_t>(rec_size));
        if (rec_size > 0 && !in.read(reinterpret_cast<char*>(rec_bytes.data()), static_cast<std::streamsize>(rec_size))) {
            if (err) *err = "Failed to read recovery section payload";
            return false;
        }
        if (!integrity::RecoveryManager::deserialize(rec_bytes.data(), rec_bytes.size(), index_.recovery)) {
            if (err) *err = "Failed to deserialize recovery section";
            return false;
        }
    }

    is_open_ = true;
    return true;
}

bool ArchiveReader::try_recover_block(std::ifstream& in,
                                        uint64_t global_block_idx,
                                        const BlockHeader& target_bh,
                                        std::vector<uint8_t>& out_raw) const {
    if (index_.recovery.empty()) return false;

    const integrity::RecoveryGroup* group = nullptr;
    for (const auto& g : index_.recovery.groups) {
        if (global_block_idx >= g.start_block_idx &&
            global_block_idx < g.start_block_idx + g.k) {
            group = &g;
            break;
        }
    }
    if (!group) return false;

    std::vector<std::vector<uint8_t>> payloads(group->k);
    std::vector<bool> present(group->k, false);

    for (uint16_t j = 0; j < group->k; ++j) {
        const uint64_t idx = group->start_block_idx + j;
        if (idx >= index_.blocks.size()) return false;
        const auto& bi = index_.blocks[static_cast<std::size_t>(idx)];

        in.clear();
        in.seekg(static_cast<std::streamoff>(bi.offset), std::ios::beg);
        BlockHeader bh;
        if (!io::read_u32_le(in, bh.file_id) ||
            !io::read_u32_le(in, bh.block_id) ||
            !io::read_u8(in, bh.algo_id) ||
            !io::read_u8(in, bh.flags) ||
            !io::read_u32_le(in, bh.orig_size) ||
            !io::read_u32_le(in, bh.comp_size) ||
            !io::read_u32_le(in, bh.crc32)) {
            continue;
        }
        if (bh.comp_size != bi.comp_size) continue;

        std::vector<uint8_t> comp(bh.comp_size);
        if (bh.comp_size > 0 &&
            !in.read(reinterpret_cast<char*>(comp.data()), static_cast<std::streamsize>(bh.comp_size))) {
            continue;
        }
        auto comp_algo = make_compressor(bh.algo_id);
        std::vector<uint8_t> test_raw;
        if (!comp_algo ||
            !comp_algo->decompress(comp.data(), comp.size(), test_raw) ||
            test_raw.size() != bh.orig_size ||
            compressx::integrity::crc32(test_raw.data(), test_raw.size()) != bh.crc32) {
            continue;
        }
        payloads[j] = std::move(comp);
        present[j] = true;
    }

    if (!integrity::RecoveryManager::recover_group(*group, payloads, present)) {
        return false;
    }

    const std::size_t target_j = static_cast<std::size_t>(global_block_idx - group->start_block_idx);
    const uint32_t expected_comp_size = index_.blocks[static_cast<std::size_t>(global_block_idx)].comp_size;
    if (payloads[target_j].size() < expected_comp_size) return false;
    payloads[target_j].resize(expected_comp_size);

    auto comp_algo = make_compressor(target_bh.algo_id);
    if (!comp_algo || !comp_algo->decompress(payloads[target_j].data(), payloads[target_j].size(), out_raw)) {
        return false;
    }
    if (out_raw.size() != target_bh.orig_size) return false;
    if (compressx::integrity::crc32(out_raw.data(), out_raw.size()) != target_bh.crc32) {
        return false;
    }
    return true;
}

bool ArchiveReader::process_file(std::ifstream& in,
                                 const FileEntry& fe,
                                 std::ofstream* out_file,
                                 std::string* err,
                                 integrity::RecoveryReport* report) const {
    if (fe.is_directory() || fe.orig_size == 0) {
        return true;
    }

    struct IndexedBlock {
        BlockIndexEntry bi;
        uint64_t global_idx = 0;
    };
    std::vector<IndexedBlock> blocks;
    for (uint64_t idx = 0; idx < index_.blocks.size(); ++idx) {
        if (index_.blocks[static_cast<std::size_t>(idx)].file_id == fe.file_id) {
            blocks.push_back(IndexedBlock{index_.blocks[static_cast<std::size_t>(idx)], idx});
        }
    }
    std::sort(blocks.begin(), blocks.end(), [](const IndexedBlock& a, const IndexedBlock& b) {
        return a.bi.block_id < b.bi.block_id;
    });

    uint64_t total_decompressed = 0;
    uint32_t running_file_crc = 0;

    struct DecompResult {
        bool ok = false;
        std::string error;
        BlockHeader bh{};
        uint64_t global_idx = 0;
        std::vector<uint8_t> raw_buf;
    };

    performance::ThreadPool pool;
    const std::size_t max_in_flight = pool.thread_count() * 2;
    std::deque<std::future<DecompResult>> pending;

    auto flush_one = [&]() -> bool {
        DecompResult res = pending.front().get();
        pending.pop_front();
        if (!res.ok) {
            if (try_recover_block(in, res.global_idx, res.bh, res.raw_buf)) {
                if (report) ++report->recovered_blocks;
            } else {
                if (report) {
                    ++report->unrecoverable_blocks;
                    report->add_affected_file(fe.path);
                }
                if (err) *err = res.error;
                return false;
            }
        }
        running_file_crc = compressx::integrity::crc32(res.raw_buf.data(), res.raw_buf.size(), running_file_crc);
        total_decompressed += res.raw_buf.size();

        if (out_file && !res.raw_buf.empty()) {
            out_file->write(reinterpret_cast<const char*>(res.raw_buf.data()),
                            static_cast<std::streamsize>(res.raw_buf.size()));
            if (!(*out_file)) {
                if (err) *err = "Failed writing extracted file: " + fe.path;
                return false;
            }
        }
        return true;
    };

    for (const auto& ib : blocks) {
        const auto& bi = ib.bi;
        in.clear();
        in.seekg(static_cast<std::streamoff>(bi.offset), std::ios::beg);
        BlockHeader bh;
        if (!io::read_u32_le(in, bh.file_id) ||
            !io::read_u32_le(in, bh.block_id) ||
            !io::read_u8(in, bh.algo_id) ||
            !io::read_u8(in, bh.flags) ||
            !io::read_u32_le(in, bh.orig_size) ||
            !io::read_u32_le(in, bh.comp_size) ||
            !io::read_u32_le(in, bh.crc32)) {
            if (err) *err = "Failed to read block header";
            return false;
        }
        if (bh.file_id != fe.file_id || bh.comp_size != bi.comp_size) {
            if (err) *err = "Block metadata mismatch";
            return false;
        }

        auto comp_buf = std::make_shared<std::vector<uint8_t>>(bh.comp_size);
        if (bh.comp_size > 0 &&
            !in.read(reinterpret_cast<char*>(comp_buf->data()), static_cast<std::streamsize>(bh.comp_size))) {
            if (err) *err = "Truncated block payload";
            return false;
        }

        const std::string path_copy = fe.path;
        const uint64_t gidx = ib.global_idx;
        pending.push_back(pool.submit([comp_buf, bh, gidx, path_copy]() -> DecompResult {
            DecompResult r;
            r.bh = bh;
            r.global_idx = gidx;
            auto compressor = make_compressor(bh.algo_id);
            if (!compressor) {
                r.error = "Unsupported block algorithm ID";
                return r;
            }
            if (!compressor->decompress(comp_buf->data(), comp_buf->size(), r.raw_buf)) {
                r.error = "Decompression failed for " + path_copy;
                return r;
            }
            if (r.raw_buf.size() != bh.orig_size) {
                r.error = "Decompressed block size mismatch for " + path_copy;
                return r;
            }
            if (compressx::integrity::crc32(r.raw_buf.data(), r.raw_buf.size()) != bh.crc32) {
                r.error = "Block CRC32 mismatch for " + path_copy;
                return r;
            }
            r.ok = true;
            return r;
        }));

        while (pending.size() >= max_in_flight) {
            if (!flush_one()) return false;
        }
    }

    while (!pending.empty()) {
        if (!flush_one()) return false;
    }

    if (total_decompressed != fe.orig_size) {
        if (err) *err = "Total decompressed size mismatch for " + fe.path;
        return false;
    }
    if (running_file_crc != fe.file_crc32) {
        if (err) *err = "File CRC32 mismatch for " + fe.path;
        return false;
    }

    return true;
}

bool ArchiveReader::extract(const std::filesystem::path& dest_dir,
                            const std::string& filter_path,
                            std::string* err,
                            integrity::RecoveryReport* report) {
    if (!is_open_) {
        if (err) *err = "Archive is not open";
        return false;
    }

    std::ifstream in(archive_path_, std::ios::binary);
    if (!in) {
        if (err) *err = "Failed to open archive for reading";
        return false;
    }

    integrity::RecoveryReport local_report;
    integrity::RecoveryReport* active_report = report ? report : &local_report;
    bool matched_any = false;
    bool all_ok = true;
    std::error_code ec;

    for (const auto& fe : index_.files) {
        if (!filter_path.empty() && fe.path != filter_path) {
            continue;
        }
        matched_any = true;

        std::filesystem::path target;
        if (!compressx::filesystem::resolve_safe_extract_path(dest_dir, fe.path, target)) {
            if (err) *err = "Rejected unsafe extraction path: " + fe.path;
            return false;
        }

        if (fe.is_directory()) {
            std::filesystem::create_directories(target, ec);
            if (ec) {
                if (err) *err = "Failed to create directory: " + target.string();
                return false;
            }
            continue;
        }

        if (target.has_parent_path()) {
            std::filesystem::create_directories(target.parent_path(), ec);
            if (ec) {
                if (err) *err = "Failed to create parent directory: " + target.parent_path().string();
                return false;
            }
        }

        std::ofstream out_file(target, std::ios::binary | std::ios::trunc);
        if (!out_file) {
            if (err) *err = "Failed to create output file: " + target.string();
            return false;
        }

        if (!process_file(in, fe, &out_file, err, active_report)) {
            out_file.close();
            std::filesystem::remove(target, ec);
            all_ok = false;
        }
    }

    if (!filter_path.empty() && !matched_any) {
        if (err) *err = "File not found in archive: " + filter_path;
        return false;
    }

    return all_ok && active_report->unrecoverable_blocks == 0;
}

bool ArchiveReader::test_integrity(std::string* err,
                                   integrity::RecoveryReport* report) {
    if (!is_open_) {
        if (err) *err = "Archive is not open";
        return false;
    }

    std::ifstream in(archive_path_, std::ios::binary);
    if (!in) {
        if (err) *err = "Failed to open archive for testing";
        return false;
    }

    integrity::RecoveryReport local_report;
    integrity::RecoveryReport* active_report = report ? report : &local_report;
    bool all_ok = true;
    for (const auto& fe : index_.files) {
        if (!process_file(in, fe, nullptr, err, active_report)) {
            all_ok = false;
        }
    }
    return all_ok && active_report->unrecoverable_blocks == 0;
}

} // namespace compressx::archive
