#include <gtest/gtest.h>

#include <cstdint>
#include <filesystem>
#include <fstream>
#include <string>
#include <vector>

#include "archive/archive_reader.hpp"
#include "archive/archive_writer.hpp"
#include "integrity/recovery_manager.hpp"
#include "integrity/reed_solomon.hpp"

namespace fs = std::filesystem;
using namespace compressx::archive;
using namespace compressx::integrity;

namespace {

struct TempDirGuard {
    fs::path path;
    explicit TempDirGuard(const std::string& name) {
        path = fs::temp_directory_path() / name;
        std::error_code ec;
        fs::remove_all(path, ec);
        fs::create_directories(path, ec);
    }
    ~TempDirGuard() {
        std::error_code ec;
        fs::remove_all(path, ec);
    }
};

void write_bytes(const fs::path& p, const std::string& content) {
    fs::create_directories(p.parent_path());
    std::ofstream out(p, std::ios::binary | std::ios::trunc);
    out.write(content.data(), static_cast<std::streamsize>(content.size()));
}

std::string read_bytes(const fs::path& p) {
    std::ifstream in(p, std::ios::binary);
    return std::string(std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>());
}

void flip_byte_at(const fs::path& p, uint64_t offset) {
    std::fstream f(p, std::ios::binary | std::ios::in | std::ios::out);
    ASSERT_TRUE(static_cast<bool>(f));
    f.seekg(static_cast<std::streamoff>(offset), std::ios::beg);
    char b = 0;
    f.get(b);
    b ^= 0x5A;
    f.seekp(static_cast<std::streamoff>(offset), std::ios::beg);
    f.put(b);
}

} // namespace

TEST(ReedSolomonTest, EncodeReconstructAndTooManyErasures) {
    constexpr std::size_t k = 5;
    constexpr std::size_t m = 2;
    constexpr std::size_t shard_size = 64;

    std::vector<std::vector<uint8_t>> data(k, std::vector<uint8_t>(shard_size));
    std::vector<const uint8_t*> ptrs(k);
    for (std::size_t i = 0; i < k; ++i) {
        for (std::size_t j = 0; j < shard_size; ++j) {
            data[i][j] = static_cast<uint8_t>((i * 37 + j * 13) & 0xFF);
        }
        ptrs[i] = data[i].data();
    }

    std::vector<std::vector<uint8_t>> parity;
    ASSERT_TRUE(ReedSolomon::encode(ptrs, shard_size, m, parity));

    // Corrupt 2 data shards (within m = 2)
    std::vector<std::vector<uint8_t>> shards(k + m);
    for (std::size_t i = 0; i < k; ++i) shards[i] = data[i];
    for (std::size_t p = 0; p < m; ++p) shards[k + p] = parity[p];

    std::vector<bool> present(k + m, true);
    present[1] = false;
    present[3] = false;
    shards[1].clear();
    shards[3].clear();

    ASSERT_TRUE(ReedSolomon::reconstruct(shards, present, k, m));
    EXPECT_EQ(shards[1], data[1]);
    EXPECT_EQ(shards[3], data[3]);

    // 3 erasures (> m = 2) must fail
    present[0] = false;
    shards[0].clear();
    EXPECT_FALSE(ReedSolomon::reconstruct(shards, present, k, m));
}

TEST(RecoveryManagerTest, OverheadMatchesProtectionLevel) {
    EXPECT_EQ(RecoveryManager::parity_count_for(20, ProtectionLevel::Standard), 0);
    EXPECT_EQ(RecoveryManager::parity_count_for(20, ProtectionLevel::Protected), 1); // 5%
    EXPECT_EQ(RecoveryManager::parity_count_for(20, ProtectionLevel::Maximum), 3);   // 15%
}

TEST(ArchiveRecoveryTest, RecoverOneCorruptBlockAndReportUnrecoverable) {
    TempDirGuard guard("compressx_rs_archive");
    const fs::path src = guard.path / "src";
    const fs::path arc_prot = guard.path / "prot.cx";
    const fs::path dst1 = guard.path / "out1";
    const fs::path dst2 = guard.path / "out2";

    const std::string data_a(4096, 'A');
    const std::string data_b(4096, 'B');
    const std::string data_c(4096, 'C');
    write_bytes(src / "a.bin", data_a);
    write_bytes(src / "b.bin", data_b);
    write_bytes(src / "c.bin", data_c);

    // 1024-byte blocks -> 12 blocks total; Protected gives 1 parity shard for the group
    ArchiveWriter writer(0, 1024); // Store for deterministic block payloads
    writer.set_protection(ProtectionLevel::Protected);
    std::string err;
    ASSERT_TRUE(writer.write_archive(arc_prot, {src / "a.bin", src / "b.bin", src / "c.bin"}, &err)) << err;

    ArchiveReader reader;
    ASSERT_TRUE(reader.open(arc_prot, &err)) << err;
    ASSERT_GE(reader.index().blocks.size(), 4u);

    // Corrupt 1 block in a.bin
    flip_byte_at(arc_prot, reader.index().blocks[0].offset + 22u);

    RecoveryReport rep1;
    ASSERT_TRUE(reader.extract(dst1, "", &err, &rep1)) << err;
    EXPECT_EQ(rep1.recovered_blocks, 1u);
    EXPECT_EQ(rep1.unrecoverable_blocks, 0u);
    EXPECT_EQ(read_bytes(dst1 / "a.bin"), data_a);
    EXPECT_EQ(read_bytes(dst1 / "b.bin"), data_b);
    EXPECT_EQ(read_bytes(dst1 / "c.bin"), data_c);

    // Corrupt a second block in the same Protected group (> 1 parity) -> unrecoverable
    flip_byte_at(arc_prot, reader.index().blocks[4].offset + 22u);

    RecoveryReport rep2;
    EXPECT_FALSE(reader.extract(dst2, "", &err, &rep2));
    EXPECT_GT(rep2.unrecoverable_blocks, 0u);
    EXPECT_FALSE(rep2.affected_files.empty());
    // Unaffected file c.bin still extracts
    EXPECT_EQ(read_bytes(dst2 / "c.bin"), data_c);
}
