#pragma once

// Complexity:
// - ArchiveIndex lookup: O(1) average via HashTable for file lookup, O(B) for block filtering

#include <array>
#include <cstdint>
#include <string>
#include <vector>

#include "integrity/recovery_manager.hpp"

namespace compressx::archive {

inline constexpr std::array<uint8_t, 4> kHeaderMagic = {0x43, 0x58, 0x01, 0x00}; // "CX\x01\x00"
inline constexpr std::array<uint8_t, 4> kFooterMagic = {0x43, 0x58, 0x45, 0x4E}; // "CXEN"
inline constexpr uint16_t kFormatVersion = 1;
inline constexpr uint32_t kDefaultBlockSize = 1024u * 1024u; // 1 MB

struct ArchiveHeader {
    std::array<uint8_t, 4> magic = kHeaderMagic;
    uint16_t version = kFormatVersion;
    uint16_t flags = 0;
    uint32_t file_count = 0;
    uint64_t block_count = 0;
};

struct FileEntry {
    uint32_t file_id = 0;
    std::string path;
    uint64_t orig_size = 0;
    int64_t mtime = 0;
    uint32_t file_crc32 = 0;

    bool is_directory() const noexcept {
        return !path.empty() && path.back() == '/';
    }
};

struct BlockHeader {
    uint32_t file_id = 0;
    uint32_t block_id = 0;
    uint8_t algo_id = 0;
    uint8_t flags = 0;
    uint32_t orig_size = 0;
    uint32_t comp_size = 0;
    uint32_t crc32 = 0;
};

struct BlockIndexEntry {
    uint32_t file_id = 0;
    uint32_t block_id = 0;
    uint64_t offset = 0;
    uint32_t comp_size = 0;
};

struct ArchiveFooter {
    uint64_t index_offset = 0;
    std::array<uint8_t, 4> magic = kFooterMagic;
    uint32_t footer_crc32 = 0;
};

struct ArchiveIndex {
    ArchiveHeader header;
    std::vector<FileEntry> files;
    std::vector<BlockIndexEntry> blocks;
    integrity::RecoverySection recovery;
    ArchiveFooter footer;

    void clear() {
        header = ArchiveHeader{};
        files.clear();
        blocks.clear();
        recovery = integrity::RecoverySection{};
        footer = ArchiveFooter{};
    }

    std::vector<BlockIndexEntry> blocks_for_file(uint32_t file_id) const {
        std::vector<BlockIndexEntry> out;
        for (const auto& b : blocks) {
            if (b.file_id == file_id) {
                out.push_back(b);
            }
        }
        return out;
    }
};

} // namespace compressx::archive
