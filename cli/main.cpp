#include <chrono>
#include <filesystem>
#include <iostream>
#include <optional>
#include <string>
#include <vector>

#include "archive/archive_reader.hpp"
#include "archive/archive_writer.hpp"
#include "core/adaptive_selector.hpp"
#include "core/version.hpp"
#include "integrity/recovery_manager.hpp"
#include "performance/metrics.hpp"

namespace {

void print_usage() {
    std::cerr << "CompressX CLI v" << compressx::core::version() << "\n"
              << "Usage:\n"
              << "  cx_cli compress <inputs...> -o <out.cx> [--algo rle|huffman|lz77|store] [--mode quick|balanced|max] [--protection standard|protected|maximum]\n"
              << "  cx_cli extract <out.cx> -d <dir> [--file <path>]\n"
              << "  cx_cli list <out.cx>\n"
              << "  cx_cli test <out.cx>\n"
              << "  cx_cli bench <path> [--mode quick|balanced|max]\n";
}

bool parse_protection(const std::string& s, compressx::integrity::ProtectionLevel& out_lvl) {
    if (s == "standard") { out_lvl = compressx::integrity::ProtectionLevel::Standard; return true; }
    if (s == "protected") { out_lvl = compressx::integrity::ProtectionLevel::Protected; return true; }
    if (s == "maximum") { out_lvl = compressx::integrity::ProtectionLevel::Maximum; return true; }
    return false;
}

void print_recovery_report(const compressx::integrity::RecoveryReport& rep) {
    if (rep.recovered_blocks > 0 || rep.unrecoverable_blocks > 0) {
        std::cout << "Recovery: recovered_blocks=" << rep.recovered_blocks
                  << " unrecoverable_blocks=" << rep.unrecoverable_blocks << "\n";
        if (!rep.affected_files.empty()) {
            std::cout << "Affected files:\n";
            for (const auto& f : rep.affected_files) {
                std::cout << "  " << f << "\n";
            }
        }
    }
}

bool parse_algo(const std::string& s, uint8_t& out_id) {
    if (s == "store") { out_id = 0; return true; }
    if (s == "rle") { out_id = 1; return true; }
    if (s == "huffman") { out_id = 2; return true; }
    if (s == "lz77") { out_id = 3; return true; }
    return false;
}

bool parse_mode(const std::string& s, compressx::core::CompressionMode& out_mode) {
    if (s == "quick") { out_mode = compressx::core::CompressionMode::Quick; return true; }
    if (s == "balanced") { out_mode = compressx::core::CompressionMode::Balanced; return true; }
    if (s == "max") { out_mode = compressx::core::CompressionMode::Max; return true; }
    return false;
}

} // namespace

int main(int argc, char* argv[]) {
    if (argc < 2) {
        print_usage();
        return 1;
    }

    const std::string cmd = argv[1];
    std::string err;

    if (cmd == "compress") {
        std::vector<std::filesystem::path> inputs;
        std::filesystem::path out_path;
        uint8_t algo_id = 3; // default lz77
        std::optional<compressx::core::CompressionMode> mode_opt;
        auto protection = compressx::integrity::ProtectionLevel::Standard;

        for (int i = 2; i < argc; ++i) {
            const std::string arg = argv[i];
            if (arg == "-o" && i + 1 < argc) {
                out_path = argv[++i];
            } else if (arg == "--algo" && i + 1 < argc) {
                if (!parse_algo(argv[++i], algo_id)) {
                    std::cerr << "Error: unknown algorithm\n";
                    return 1;
                }
            } else if (arg == "--mode" && i + 1 < argc) {
                compressx::core::CompressionMode m;
                if (!parse_mode(argv[++i], m)) {
                    std::cerr << "Error: unknown mode\n";
                    return 1;
                }
                mode_opt = m;
            } else if (arg == "--protection" && i + 1 < argc) {
                if (!parse_protection(argv[++i], protection)) {
                    std::cerr << "Error: unknown protection level\n";
                    return 1;
                }
            } else {
                inputs.emplace_back(arg);
            }
        }

        if (inputs.empty() || out_path.empty()) {
            print_usage();
            return 1;
        }

        bool ok = false;
        if (mode_opt.has_value()) {
            compressx::archive::ArchiveWriter writer(*mode_opt);
            writer.set_protection(protection);
            ok = writer.write_archive(out_path, inputs, &err);
        } else {
            compressx::archive::ArchiveWriter writer(algo_id);
            writer.set_protection(protection);
            ok = writer.write_archive(out_path, inputs, &err);
        }
        if (!ok) {
            std::cerr << "Error: " << err << "\n";
            return 1;
        }
        std::cout << "Created " << out_path.string() << "\n";
        return 0;
    }

    if (cmd == "extract") {
        if (argc < 3) {
            print_usage();
            return 1;
        }
        std::filesystem::path archive_path = argv[2];
        std::filesystem::path dest_dir = ".";
        std::string filter_file;

        for (int i = 3; i < argc; ++i) {
            const std::string arg = argv[i];
            if (arg == "-d" && i + 1 < argc) {
                dest_dir = argv[++i];
            } else if (arg == "--file" && i + 1 < argc) {
                filter_file = argv[++i];
            } else {
                std::cerr << "Error: unknown option " << arg << "\n";
                return 1;
            }
        }

        compressx::archive::ArchiveReader reader;
        compressx::integrity::RecoveryReport rep;
        if (!reader.open(archive_path, &err)) {
            std::cerr << "Error: " << err << "\n";
            return 1;
        }
        const bool ok = reader.extract(dest_dir, filter_file, &err, &rep);
        print_recovery_report(rep);
        if (!ok) {
            std::cerr << "Error: " << err << "\n";
            return 1;
        }
        std::cout << "Extracted to " << dest_dir.string() << "\n";
        return 0;
    }

    if (cmd == "list") {
        if (argc != 3) {
            print_usage();
            return 1;
        }
        compressx::archive::ArchiveReader reader;
        if (!reader.open(argv[2], &err)) {
            std::cerr << "Error: " << err << "\n";
            return 1;
        }
        for (const auto& fe : reader.list()) {
            std::cout << fe.orig_size << "\t" << fe.path << "\n";
        }
        return 0;
    }

    if (cmd == "test") {
        if (argc != 3) {
            print_usage();
            return 1;
        }
        compressx::archive::ArchiveReader reader;
        compressx::integrity::RecoveryReport rep;
        if (!reader.open(argv[2], &err)) {
            std::cerr << "Integrity check FAILED: " << err << "\n";
            return 1;
        }
        const bool ok = reader.test_integrity(&err, &rep);
        print_recovery_report(rep);
        if (!ok) {
            std::cerr << "Integrity check FAILED: " << err << "\n";
            return 1;
        }
        std::cout << "Integrity check PASSED\n";
        return 0;
    }

    if (cmd == "bench") {
        if (argc < 3) {
            print_usage();
            return 1;
        }
        std::filesystem::path target = argv[2];
        compressx::core::CompressionMode mode = compressx::core::CompressionMode::Quick;
        for (int i = 3; i < argc; ++i) {
            const std::string arg = argv[i];
            if (arg == "--mode" && i + 1 < argc) {
                if (!parse_mode(argv[++i], mode)) {
                    std::cerr << "Error: unknown mode\n";
                    return 1;
                }
            }
        }

        const std::filesystem::path temp_arc = std::filesystem::temp_directory_path() / "compressx_bench.cx";
        compressx::performance::MetricsCollector metrics;
        compressx::archive::ArchiveWriter writer(mode);
        if (!writer.write_archive(temp_arc, {target}, &err, &metrics)) {
            std::cerr << "Benchmark compress failed: " << err << "\n";
            return 1;
        }

        const auto d0 = std::chrono::steady_clock::now();
        compressx::archive::ArchiveReader reader;
        if (!reader.open(temp_arc, &err) || !reader.test_integrity(&err)) {
            std::cerr << "Benchmark decompress/verify failed: " << err << "\n";
            return 1;
        }
        const auto d1 = std::chrono::steady_clock::now();
        metrics.decompress_ms = std::chrono::duration<double, std::milli>(d1 - d0).count();

        std::error_code ec;
        std::filesystem::remove(temp_arc, ec);

        std::cout << metrics.format_report();
        return 0;
    }

    print_usage();
    return 1;
}
