#pragma once

#include <QButtonGroup>
#include <QLabel>
#include <QListWidget>
#include <QMainWindow>
#include <QProgressBar>
#include <QPushButton>
#include <QStackedWidget>
#include <QThread>
#include <QStringList>

#include "gui/analytics_dashboard.hpp"
#include "gui/archive_browser.hpp"
#include "gui/worker.hpp"

namespace compressx::gui {

class MainWindow : public QMainWindow {
    Q_OBJECT
public:
    explicit MainWindow(QWidget* parent = nullptr);
    ~MainWindow() override;

protected:
    void dragEnterEvent(QDragEnterEvent* event) override;
    void dropEvent(QDropEvent* event) override;

private slots:
    void onAddFiles();
    void onAddFolder();
    void onCreateArchive();
    void onOpenArchive();
    void onCancelJob();

private:
    QStringList staged_inputs_;
    QListWidget* input_list_ = nullptr;
    QLabel* total_size_label_ = nullptr;

    QStackedWidget* pages_ = nullptr;
    QButtonGroup* nav_group_ = nullptr;
    ArchiveBrowser* browser_ = nullptr;
    AnalyticsDashboard* analytics_ = nullptr;
    QListWidget* history_list_ = nullptr;

    QProgressBar* progress_bar_ = nullptr;
    QLabel* status_label_ = nullptr;
    QPushButton* cancel_btn_ = nullptr;

    QThread* active_thread_ = nullptr;
    CompressWorker* active_compress_worker_ = nullptr;

    void addInputs(const QStringList& paths);
    void updateTotalSizeLabel();
    void openArchiveFile(const QString& path);
    void startExtract(const QString& archivePath, const QString& destDir, const QString& filterPath);
#ifdef COMPRESSX_ENABLE_ZIP
    void startZipExtract(const QString& zipPath);
#endif
    void setBusy(bool busy);
};

} // namespace compressx::gui
