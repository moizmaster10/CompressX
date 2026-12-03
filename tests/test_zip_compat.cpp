#include <gtest/gtest.h>

#include <cstdint>
#include <filesystem>
#include <fstream>
#include <string>
#include <vector>

#include "integrity/crc32.hpp"
#include "zip_compat/zip_extractor.hpp"

namespace fs = std::filesystem;
using namespace compressx::zip_compat;

namespace {

void append_u16(std::vector<uint8_t>& out, uint16_t v) {
    out.push_back(static_cast<uint8_t>(v & 0xFFu));
    out.push_back(static_cast<uint8_t>((v >> 8) & 0xFFu));
}

void append_u32(std::vector<uint8_t>& out, uint32_t v) {
    for (int i = 0; i < 4; ++i) {
        out.push_back(static_cast<uint8_t>((v >> (i * 8)) & 0xFFu));
    }
}

std::vector<uint8_t> make_single_store_zip(const std::string& filename, const std::string& content) {
    const uint32_t crc = compressx::integrity::crc32(
        reinterpret_cast<const uint8_t*>(content.data()), content.size());
    const uint32_t sz = static_cast<uint32_t>(content.size());
    const uint16_t fn_len = static_cast<uint16_t>(filename.size());

    std::vector<uint8_t> zip;
    // Local file header
    append_u32(zip, 0x04034B50u);
    append_u16(zip, 20);      // version needed
    append_u16(zip, 0);       // flags
    append_u16(zip, 0);       // compression = Store (0)
    append_u16(zip, 0);       // mod time
    append_u16(zip, 0);       // mod date
    append_u32(zip, crc);
    append_u32(zip, sz);
    append_u32(zip, sz);
    append_u16(zip, fn_len);
    append_u16(zip, 0);       // extra len
    zip.insert(zip.end(), filename.begin(), filename.end());
    zip.insert(zip.end(), content.begin(), content.end());

    const uint32_t cd_offset = static_cast<uint32_t>(zip.size());
    // Central directory header
    append_u32(zip, 0x02014B50u);
    append_u16(zip, 20);      // version made by
    append_u16(zip, 20);      // version needed
    append_u16(zip, 0);       // flags
    append_u16(zip, 0);       // compression = Store (0)
    append_u16(zip, 0);       // mod time
    append_u16(zip, 0);       // mod date
    append_u32(zip, crc);
    append_u32(zip, sz);
    append_u32(zip, sz);
    append_u16(zip, fn_len);
    append_u16(zip, 0);       // extra len
    append_u16(zip, 0);       // comment len
    append_u16(zip, 0);       // disk start
    append_u16(zip, 0);       // internal attrs
    append_u32(zip, 0);       // external attrs
    append_u32(zip, 0);       // local header offset
    zip.insert(zip.end(), filename.begin(), filename.end());

    const uint32_t cd_size = static_cast<uint32_t>(zip.size()) - cd_offset;
    // End of central directory
    append_u32(zip, 0x06054B50u);
    append_u16(zip, 0);       // disk number
    append_u16(zip, 0);       // cd start disk
    append_u16(zip, 1);       // entries on disk
    append_u16(zip, 1);       // total entries
    append_u32(zip, cd_size);
    append_u32(zip, cd_offset);
    append_u16(zip, 0);       // comment len
    return zip;
}

} // namespace

TEST(ZipCompatTest, ExtractsSmallZipSafely) {
    const fs::path base = fs::temp_directory_path() / "compressx_zip_test";
    std::error_code ec;
    fs::remove_all(base, ec);
    fs::create_directories(base, ec);

    const fs::path zip_path = base / "sample.zip";
    const fs::path out_dir = base / "out";
    const std::vector<uint8_t> bytes = make_single_store_zip("hello/note.txt", "Hello from ZIP!");
    {
        std::ofstream out(zip_path, std::ios::binary | std::ios::trunc);
        out.write(reinterpret_cast<const char*>(bytes.data()), static_cast<std::streamsize>(bytes.size()));
    }

    std::string err;
    ASSERT_TRUE(extract_zip(zip_path, out_dir, &err)) << err;

    std::ifstream in(out_dir / "hello" / "note.txt", std::ios::binary);
    const std::string extracted(std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>());
    EXPECT_EQ(extracted, "Hello from ZIP!");

    fs::remove_all(base, ec);
}
