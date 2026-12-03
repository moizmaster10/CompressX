#include "gui/worker.hpp"

#include <chrono>
#include <filesystem>
#include <vector>

#include "archive/archive_reader.hpp"
#include "archive/archive_writer.hpp"
#ifdef COMPRESSX_ENABLE_ZIP
#include "zip_compat/zip_extractor.hpp"
#endif

namespace compressx::gui {

CompressWorker::CompressWorker(CompressJob job, QObject* parent)
    : QObject(parent), job_(std::move(job)) {}

void CompressWorker::requestCancel() {
    cancelled_.store(true);
}

void CompressWorker::run() {
    std::vector<std::filesystem::path> inputs;
    inputs.reserve(static_cast<std::size_t>(job_.inputs.size()));
    for (const QString& s : job_.inputs) {
        inputs.emplace_back(s.toStdString());
    }

    const std::filesystem::path out_path(job_.out_archive.toStdString());
    compressx::performance::MetricsCollector metrics;
    std::string err;

    const auto start = std::chrono::steady_clock::now();
    auto progress_cb = [&](uint64_t done, uint64_t total, const std::string& cur) -> bool {
        if (cancelled_.load()) {
            return false;
        }
        const int pct = (total == 0) ? 100 : static_cast<int>((done * 100) / total);
        const double elapsed_s = std::chrono::duration<double>(
            std::chrono::steady_clock::now() - start).count();
        const double mbps = (elapsed_s > 0.001)
            ? (static_cast<double>(done) / (1024.0 * 1024.0)) / elapsed_s
            : 0.0;
        const double eta = (done > 0 && total > done && elapsed_s > 0.001)
            ? elapsed_s * (static_cast<double>(total - done) / static_cast<double>(done))
            : 0.0;

        emit progressChanged(pct, QString::fromStdString(cur), mbps, eta);
        return true;
    };

    bool ok = false;
    if (job_.mode.has_value()) {
        compressx::archive::ArchiveWriter writer(*job_.mode, job_.block_size);
        writer.set_protection(job_.protection);
        ok = writer.write_archive(out_path, inputs, &err, &metrics, progress_cb);
    } else {
        compressx::archive::ArchiveWriter writer(job_.fixed_algo_id, job_.block_size);
        writer.set_protection(job_.protection);
        ok = writer.write_archive(out_path, inputs, &err, &metrics, progress_cb);
    }

    if (!ok) {
        std::error_code ec;
        std::filesystem::remove(out_path, ec);
        emit finished(false, QString::fromStdString(err.empty() ? "Compression failed" : err), metrics);
        return;
    }

    emit progressChanged(100, QString(), metrics.compress_throughput_mbps(), 0.0);
    emit finished(true, "Archive created successfully.", metrics);
}

ExtractWorker::ExtractWorker(QString archivePath, QString destDir, QString filterPath, QObject* parent)
    : QObject(parent),
      archive_path_(std::move(archivePath)),
      dest_dir_(std::move(destDir)),
      filter_path_(std::move(filterPath)) {}

void ExtractWorker::run() {
    compressx::archive::ArchiveReader reader;
    std::string err;
    if (!reader.open(archive_path_.toStdString(), &err)) {
        emit finished(false, QString::fromStdString(err));
        return;
    }
    compressx::integrity::RecoveryReport rep;
    const bool ok = reader.extract(dest_dir_.toStdString(), filter_path_.toStdString(), &err, &rep);

    QString msg = ok ? "Extraction completed." : QString::fromStdString(err);
    if (rep.recovered_blocks > 0 || rep.unrecoverable_blocks > 0) {
        msg += QString("\nRecovery status: %1 block(s) recovered, %2 unrecoverable.")
                   .arg(rep.recovered_blocks)
                   .arg(rep.unrecoverable_blocks);
        if (!rep.affected_files.empty()) {
            msg += "\nAffected files:";
            for (const auto& f : rep.affected_files) {
                msg += "\n  - " + QString::fromStdString(f);
            }
        }
    }
    emit finished(ok, msg);
}

#ifdef COMPRESSX_ENABLE_ZIP
ZipExtractWorker::ZipExtractWorker(QString zipPath, QString destDir, QObject* parent)
    : QObject(parent), zip_path_(std::move(zipPath)), dest_dir_(std::move(destDir)) {}

void ZipExtractWorker::run() {
    std::string err;
    const bool ok = compressx::zip_compat::extract_zip(zip_path_.toStdString(), dest_dir_.toStdString(), &err);
    emit finished(ok, ok ? "ZIP extraction completed." : QString::fromStdString(err));
}
#endif

} // namespace compressx::gui
