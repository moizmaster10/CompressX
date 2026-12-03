#include <gtest/gtest.h>

#include <cstdint>
#include <filesystem>
#include <fstream>
#include <string>
#include <vector>

#include "archive/archive_reader.hpp"
#include "archive/archive_writer.hpp"
#include "filesystem/path_utils.hpp"
#include "integrity/crc32.hpp"

namespace fs = std::filesystem;
using namespace compressx::archive;
using namespace compressx::filesystem;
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

} // namespace

TEST(Crc32Test, KnownVectorAndIncremental) {
    const std::string s = "123456789";
    const uint32_t full = crc32(reinterpret_cast<const uint8_t*>(s.data()), s.size());
    EXPECT_EQ(full, 0xCBF43926u);

    uint32_t inc = crc32(reinterpret_cast<const uint8_t*>(s.data()), 4);
    inc = crc32(reinterpret_cast<const uint8_t*>(s.data() + 4), 5, inc);
    EXPECT_EQ(inc, 0xCBF43926u);
}

TEST(PathSecurityTest, RejectsMaliciousPaths) {
    EXPECT_TRUE(is_safe_relative_path("folder/file.txt"));
    EXPECT_TRUE(is_safe_relative_path("empty_dir/"));

    EXPECT_FALSE(is_safe_relative_path(""));
    EXPECT_FALSE(is_safe_relative_path("../secret.txt"));
    EXPECT_FALSE(is_safe_relative_path("a/../../secret.txt"));
    EXPECT_FALSE(is_safe_relative_path("/etc/passwd"));
    EXPECT_FALSE(is_safe_relative_path("C:\\Windows\\System32\\cmd.exe"));
    EXPECT_FALSE(is_safe_relative_path("a\\b.txt"));
    EXPECT_FALSE(is_safe_relative_path("./a.txt"));

    fs::path out;
    EXPECT_FALSE(resolve_safe_extract_path("dest", "../escape.txt", out));
    EXPECT_TRUE(resolve_safe_extract_path("dest", "sub/ok.txt", out));
}

TEST(ArchiveTest, RoundTripMixedFolderByteForByte) {
    TempDirGuard guard("compressx_mixed_roundtrip");
    const fs::path src = guard.path / "src" / "bundle";
    const fs::path archive_path = guard.path / "bundle.cx";
    const fs::path dst = guard.path / "out";

    write_bytes(src / "hello.txt", "Hello, CompressX!\n");
    write_bytes(src / "empty.txt", "");
    write_bytes(src / "nested" / "deep" / "data.bin", std::string(5000, 'Z'));
    fs::create_directories(src / "empty_dir");

    ArchiveWriter writer(3); // LZ77
    std::string err;
    ASSERT_TRUE(writer.write_archive(archive_path, {src}, &err)) << err;

    ArchiveReader reader;
    ASSERT_TRUE(reader.open(archive_path, &err)) << err;
    ASSERT_TRUE(reader.test_integrity(&err)) << err;
    ASSERT_TRUE(reader.extract(dst, "", &err)) << err;

    EXPECT_EQ(read_bytes(dst / "bundle" / "hello.txt"), "Hello, CompressX!\n");
    EXPECT_EQ(read_bytes(dst / "bundle" / "empty.txt"), "");
    EXPECT_EQ(read_bytes(dst / "bundle" / "nested" / "deep" / "data.bin"), std::string(5000, 'Z'));
    EXPECT_TRUE(fs::is_directory(dst / "bundle" / "empty_dir"));
}

TEST(ArchiveTest, SelectiveExtractAndFlippedByteDetection) {
    TempDirGuard guard("compressx_selective_crc");
    const fs::path src = guard.path / "src" / "pack";
    const fs::path archive_path = guard.path / "pack.cx";
    const fs::path dst = guard.path / "sel";

    write_bytes(src / "a.txt", "Alpha content 1234567890");
    write_bytes(src / "b.txt", "Beta content 0987654321");

    ArchiveWriter writer(2); // Huffman
    std::string err;
    ASSERT_TRUE(writer.write_archive(archive_path, {src}, &err)) << err;

    ArchiveReader reader;
    ASSERT_TRUE(reader.open(archive_path, &err)) << err;
    ASSERT_TRUE(reader.extract(dst, "pack/b.txt", &err)) << err;

    EXPECT_FALSE(fs::exists(dst / "pack" / "a.txt"));
    EXPECT_EQ(read_bytes(dst / "pack" / "b.txt"), "Beta content 0987654321");

    // Flip a byte inside the first block payload
    const auto& blocks = reader.index().blocks;
    ASSERT_FALSE(blocks.empty());
    const uint64_t flip_offset = blocks[0].offset + 22u; // right after 22-byte block header

    {
        std::fstream corrupt(archive_path, std::ios::binary | std::ios::in | std::ios::out);
        ASSERT_TRUE(static_cast<bool>(corrupt));
        corrupt.seekg(static_cast<std::streamoff>(flip_offset), std::ios::beg);
        char byte = 0;
        corrupt.get(byte);
        byte ^= 0x01;
        corrupt.seekp(static_cast<std::streamoff>(flip_offset), std::ios::beg);
        corrupt.put(byte);
    }

    ArchiveReader corrupt_reader;
    ASSERT_TRUE(corrupt_reader.open(archive_path, &err)) << err;
    EXPECT_FALSE(corrupt_reader.test_integrity(&err));
}
