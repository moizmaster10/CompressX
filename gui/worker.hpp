#pragma once

#include <QObject>
#include <QString>
#include <QStringList>
#include <atomic>
#include <cstdint>
#include <optional>

#include "core/adaptive_selector.hpp"
#include "integrity/recovery_manager.hpp"
#include "performance/metrics.hpp"

namespace compressx::gui {

struct CompressJob {
    QStringList inputs;
    QString out_archive;
    std::optional<compressx::core::CompressionMode> mode;
    uint8_t fixed_algo_id = 3;
    uint32_t block_size = 1024u * 1024u;
    compressx::integrity::ProtectionLevel protection = compressx::integrity::ProtectionLevel::Standard;
};

class CompressWorker : public QObject {
    Q_OBJECT
public:
    explicit CompressWorker(CompressJob job, QObject* parent = nullptr);

public slots:
    void run();
    void requestCancel();

signals:
    void progressChanged(int percent, QString currentFile, double mbps, double etaSec);
    void finished(bool ok, QString message, compressx::performance::MetricsCollector metrics);

private:
    CompressJob job_;
    std::atomic<bool> cancelled_{false};
};

class ExtractWorker : public QObject {
    Q_OBJECT
public:
    ExtractWorker(QString archivePath, QString destDir, QString filterPath = "", QObject* parent = nullptr);

public slots:
    void run();

signals:
    void finished(bool ok, QString message);

private:
    QString archive_path_;
    QString dest_dir_;
    QString filter_path_;
};

#ifdef COMPRESSX_ENABLE_ZIP
class ZipExtractWorker : public QObject {
    Q_OBJECT
public:
    ZipExtractWorker(QString zipPath, QString destDir, QObject* parent = nullptr);

public slots:
    void run();

signals:
    void finished(bool ok, QString message);

private:
    QString zip_path_;
    QString dest_dir_;
};
#endif

} // namespace compressx::gui
