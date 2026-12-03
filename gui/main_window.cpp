#include "gui/main_window.hpp"

#include <QDragEnterEvent>
#include <QDropEvent>
#include <QFileDialog>
#include <QFileInfo>
#include <QHBoxLayout>
#include <QMessageBox>
#include <QMimeData>
#include <QUrl>
#include <QVBoxLayout>
#include <filesystem>

#include "archive/archive_reader.hpp"
#include "gui/compression_dialog.hpp"

namespace compressx::gui {

namespace {

uint64_t compute_path_bytes(const QString& p) {
    std::error_code ec;
    const std::filesystem::path fp(p.toStdString());
    if (std::filesystem::is_regular_file(fp, ec)) {
        return std::filesystem::file_size(fp, ec);
    }
    if (std::filesystem::is_directory(fp, ec)) {
        uint64_t total = 0;
        for (const auto& entry : std::filesystem::recursive_directory_iterator(fp, ec)) {
            if (entry.is_regular_file(ec)) {
                total += entry.file_size(ec);
            }
        }
        return total;
    }
    return 0;
}

QString format_bytes(uint64_t bytes) {
    const double kb = 1024.0;
    const double mb = kb * 1024.0;
    const double gb = mb * 1024.0;
    if (bytes >= gb) return QString::number(bytes / gb, 'f', 2) + " GB";
    if (bytes >= mb) return QString::number(bytes / mb, 'f', 2) + " MB";
    if (bytes >= kb) return QString::number(bytes / kb, 'f', 2) + " KB";
    return QString::number(bytes) + " B";
}

} // namespace

MainWindow::MainWindow(QWidget* parent) : QMainWindow(parent) {
    setWindowTitle("CompressX");
    resize(980, 640);
    setAcceptDrops(true);

    auto* central = new QWidget(this);
    auto* root_layout = new QHBoxLayout(central);
    root_layout->setContentsMargins(0, 0, 0, 0);
    root_layout->setSpacing(0);

    // Sidebar
    auto* sidebar = new QWidget(this);
    sidebar->setObjectName("Sidebar");
    sidebar->setFixedWidth(190);
    auto* side_layout = new QVBoxLayout(sidebar);
    side_layout->setContentsMargins(12, 16, 12, 16);
    side_layout->setSpacing(6);

    auto* brand = new QLabel("CompressX", sidebar);
    brand->setObjectName("SectionTitle");
    side_layout->addWidget(brand);
    side_layout->addSpacing(12);

    nav_group_ = new QButtonGroup(this);
    const QStringList nav_names = {"Compress", "Extract", "Browse", "Analytics", "History", "Settings"};
    for (int i = 0; i < nav_names.size(); ++i) {
        auto* btn = new QPushButton(nav_names[i], sidebar);
        btn->setObjectName("NavButton");
        btn->setCheckable(true);
        if (i == 0) btn->setChecked(true);
        nav_group_->addButton(btn, i);
        side_layout->addWidget(btn);
    }
    side_layout->addStretch();
    root_layout->addWidget(sidebar);

    // Main content + bottom status bar
    auto* right_col = new QVBoxLayout();
    right_col->setContentsMargins(20, 20, 20, 16);
    right_col->setSpacing(12);

    pages_ = new QStackedWidget(this);

    // Page 0: Compress
    auto* compress_page = new QWidget(this);
    auto* cp_layout = new QVBoxLayout(compress_page);
    auto* cp_title = new QLabel("Compress Files & Folders", compress_page);
    cp_title->setObjectName("SectionTitle");
    cp_layout->addWidget(cp_title);

    auto* drop_hint = new QLabel("Drag & drop files, folders, or .cx archives anywhere in this window.", compress_page);
    drop_hint->setObjectName("MutedLabel");
    cp_layout->addWidget(drop_hint);

    input_list_ = new QListWidget(compress_page);
    cp_layout->addWidget(input_list_, 1);

    auto* action_row = new QHBoxLayout();
    total_size_label_ = new QLabel("Total: 0 B (0 items)", compress_page);
    auto* add_files_btn = new QPushButton("Add Files", compress_page);
    auto* add_folder_btn = new QPushButton("Add Folder", compress_page);
    auto* clear_btn = new QPushButton("Clear", compress_page);
    auto* open_arc_btn = new QPushButton("Open Archive", compress_page);
    auto* create_arc_btn = new QPushButton("Create Archive", compress_page);
    create_arc_btn->setObjectName("PrimaryButton");

    action_row->addWidget(total_size_label_);
    action_row->addStretch();
    action_row->addWidget(add_files_btn);
    action_row->addWidget(add_folder_btn);
    action_row->addWidget(clear_btn);
    action_row->addWidget(open_arc_btn);
    action_row->addWidget(create_arc_btn);
    cp_layout->addLayout(action_row);

    // Page 1: Extract quick page
    auto* extract_page = new QWidget(this);
    auto* ep_layout = new QVBoxLayout(extract_page);
    auto* ep_title = new QLabel("Extract .cx Archive", extract_page);
    ep_title->setObjectName("SectionTitle");
    ep_layout->addWidget(ep_title);
    auto* ep_open_btn = new QPushButton("Open .cx Archive to Browse & Extract", extract_page);
    ep_open_btn->setObjectName("PrimaryButton");
    ep_layout->addWidget(ep_open_btn, 0, Qt::AlignLeft);

#ifdef COMPRESSX_ENABLE_ZIP
    ep_layout->addSpacing(24);
    auto* zip_title = new QLabel("ZIP (extract only)", extract_page);
    zip_title->setObjectName("SectionTitle");
    ep_layout->addWidget(zip_title);
    auto* zip_hint = new QLabel("Legacy compatibility module (separate from the .cx engine).", extract_page);
    zip_hint->setObjectName("MutedLabel");
    ep_layout->addWidget(zip_hint);
    auto* zip_btn = new QPushButton("Extract ZIP (extract only)...", extract_page);
    ep_layout->addWidget(zip_btn, 0, Qt::AlignLeft);
#endif
    ep_layout->addStretch();

    // Page 2: Browse
    browser_ = new ArchiveBrowser(this);

    // Page 3: Analytics
    analytics_ = new AnalyticsDashboard(this);

    // Page 4: History
    auto* history_page = new QWidget(this);
    auto* hp_layout = new QVBoxLayout(history_page);
    auto* hp_title = new QLabel("Operation History", history_page);
    hp_title->setObjectName("SectionTitle");
    hp_layout->addWidget(hp_title);
    history_list_ = new QListWidget(history_page);
    hp_layout->addWidget(history_list_, 1);

    // Page 5: Settings
    auto* settings_page = new QWidget(this);
    auto* sp_layout = new QVBoxLayout(settings_page);
    auto* sp_title = new QLabel("Settings", settings_page);
    sp_title->setObjectName("SectionTitle");
    sp_layout->addWidget(sp_title);
    sp_layout->addWidget(new QLabel("Default block size: 1 MB | Thread pool: Hardware concurrency", settings_page));
    sp_layout->addStretch();

    pages_->addWidget(compress_page);
    pages_->addWidget(extract_page);
    pages_->addWidget(browser_);
    pages_->addWidget(analytics_);
    pages_->addWidget(history_page);
    pages_->addWidget(settings_page);
    right_col->addWidget(pages_, 1);

    // Bottom progress area
    auto* prog_row = new QHBoxLayout();
    progress_bar_ = new QProgressBar(this);
    progress_bar_->setRange(0, 100);
    progress_bar_->setValue(0);
    status_label_ = new QLabel("Ready", this);
    cancel_btn_ = new QPushButton("Cancel", this);
    cancel_btn_->setEnabled(false);

    prog_row->addWidget(progress_bar_, 1);
    prog_row->addWidget(status_label_);
    prog_row->addWidget(cancel_btn_);
    right_col->addLayout(prog_row);

    root_layout->addLayout(right_col, 1);
    setCentralWidget(central);

    connect(nav_group_, &QButtonGroup::idClicked, pages_, &QStackedWidget::setCurrentIndex);
    connect(add_files_btn, &QPushButton::clicked, this, &MainWindow::onAddFiles);
    connect(add_folder_btn, &QPushButton::clicked, this, &MainWindow::onAddFolder);
    connect(clear_btn, &QPushButton::clicked, this, [this] {
        staged_inputs_.clear();
        input_list_->clear();
        updateTotalSizeLabel();
    });
    connect(create_arc_btn, &QPushButton::clicked, this, &MainWindow::onCreateArchive);
    connect(open_arc_btn, &QPushButton::clicked, this, &MainWindow::onOpenArchive);
    connect(ep_open_btn, &QPushButton::clicked, this, &MainWindow::onOpenArchive);
#ifdef COMPRESSX_ENABLE_ZIP
    connect(zip_btn, &QPushButton::clicked, this, [this] {
        const QString zip = QFileDialog::getOpenFileName(this, "Open ZIP (extract only)", QString(), "ZIP Archives (*.zip)");
        if (!zip.isEmpty()) startZipExtract(zip);
    });
#endif
    connect(cancel_btn_, &QPushButton::clicked, this, &MainWindow::onCancelJob);
    connect(browser_, &ArchiveBrowser::extractRequested, this, &MainWindow::startExtract);
}

MainWindow::~MainWindow() {
    if (active_thread_) {
        if (active_compress_worker_) active_compress_worker_->requestCancel();
        active_thread_->quit();
        active_thread_->wait();
    }
}

void MainWindow::dragEnterEvent(QDragEnterEvent* event) {
    if (event->mimeData()->hasUrls()) {
        event->acceptProposedAction();
    }
}

void MainWindow::dropEvent(QDropEvent* event) {
    QStringList paths;
    for (const QUrl& url : event->mimeData()->urls()) {
        const QString local = url.toLocalFile();
        if (local.isEmpty()) continue;
        if (local.endsWith(".cx", Qt::CaseInsensitive) && event->mimeData()->urls().size() == 1) {
            openArchiveFile(local);
            return;
        }
#ifdef COMPRESSX_ENABLE_ZIP
        if (local.endsWith(".zip", Qt::CaseInsensitive) && event->mimeData()->urls().size() == 1) {
            startZipExtract(local);
            return;
        }
#endif
        paths.push_back(local);
    }
    addInputs(paths);
}

void MainWindow::addInputs(const QStringList& paths) {
    for (const QString& p : paths) {
        if (!staged_inputs_.contains(p)) {
            staged_inputs_.push_back(p);
            input_list_->addItem(p);
        }
    }
    updateTotalSizeLabel();
}

void MainWindow::updateTotalSizeLabel() {
    uint64_t total = 0;
    for (const QString& p : staged_inputs_) {
        total += compute_path_bytes(p);
    }
    total_size_label_->setText(
        QString("Total: %1 (%2 items)").arg(format_bytes(total)).arg(staged_inputs_.size()));
}

void MainWindow::onAddFiles() {
    const QStringList files = QFileDialog::getOpenFileNames(this, "Select Files to Compress");
    addInputs(files);
}

void MainWindow::onAddFolder() {
    const QString dir = QFileDialog::getExistingDirectory(this, "Select Folder to Compress");
    if (!dir.isEmpty()) {
        addInputs({dir});
    }
}

void MainWindow::onCreateArchive() {
    if (staged_inputs_.isEmpty()) {
        QMessageBox::information(this, "Create Archive", "Add at least one file or folder first.");
        return;
    }
    const QString default_dir = QFileInfo(staged_inputs_.first()).absolutePath();
    CompressionDialog dlg(default_dir, this);
    if (dlg.exec() != QDialog::Accepted) return;

    CompressJob job;
    job.inputs = staged_inputs_;
    job.out_archive = dlg.archivePath();
    job.mode = dlg.selectedMode();
    job.fixed_algo_id = dlg.selectedAlgoId();
    job.block_size = dlg.selectedBlockSize();
    job.protection = dlg.selectedProtection();

    setBusy(true);
    active_thread_ = new QThread(this);
    active_compress_worker_ = new CompressWorker(job);
    active_compress_worker_->moveToThread(active_thread_);

    connect(active_thread_, &QThread::started, active_compress_worker_, &CompressWorker::run);
    connect(active_compress_worker_, &CompressWorker::progressChanged, this,
            [this](int pct, const QString& file, double mbps, double eta) {
                progress_bar_->setValue(pct);
                status_label_->setText(
                    QString("%1 | %2 MB/s | ETA %3s").arg(file).arg(mbps, 0, 'f', 1).arg(eta, 0, 'f', 1));
            });
    connect(active_compress_worker_, &CompressWorker::finished, this,
            [this, out = job.out_archive](bool ok, const QString& msg, const compressx::performance::MetricsCollector& metrics) {
                setBusy(false);
                status_label_->setText(msg);
                history_list_->addItem((ok ? "[OK] Created " : "[ERR] ") + out + " - " + msg);
                if (ok) {
                    analytics_->setMetrics(metrics);
                    pages_->setCurrentIndex(3);
                    nav_group_->button(3)->setChecked(true);
                } else {
                    QMessageBox::warning(this, "Compression", msg);
                }
                active_compress_worker_->deleteLater();
                active_compress_worker_ = nullptr;
                active_thread_->quit();
                active_thread_->wait();
                active_thread_->deleteLater();
                active_thread_ = nullptr;
            });

    active_thread_->start();
}

void MainWindow::onOpenArchive() {
    const QString path = QFileDialog::getOpenFileName(this, "Open .cx Archive", QString(), "CompressX (*.cx)");
    if (!path.isEmpty()) {
        openArchiveFile(path);
    }
}

void MainWindow::openArchiveFile(const QString& path) {
    compressx::archive::ArchiveReader reader;
    std::string err;
    if (!reader.open(path.toStdString(), &err)) {
        QMessageBox::warning(this, "Open Archive", QString::fromStdString(err));
        return;
    }
    browser_->setArchive(path, reader.list());
    pages_->setCurrentIndex(2);
    nav_group_->button(2)->setChecked(true);
    status_label_->setText("Loaded " + path);
}

void MainWindow::startExtract(const QString& archivePath, const QString& destDir, const QString& filterPath) {
    setBusy(true);
    progress_bar_->setRange(0, 0);
    status_label_->setText("Extracting...");

    auto* thread = new QThread(this);
    auto* worker = new ExtractWorker(archivePath, destDir, filterPath);
    worker->moveToThread(thread);

    connect(thread, &QThread::started, worker, &ExtractWorker::run);
    connect(worker, &ExtractWorker::finished, this,
            [this, thread, worker, archivePath](bool ok, const QString& msg) {
                progress_bar_->setRange(0, 100);
                progress_bar_->setValue(ok ? 100 : 0);
                setBusy(false);
                status_label_->setText(msg);
                history_list_->addItem((ok ? "[OK] Extracted " : "[ERR] ") + archivePath);
                if (!ok) {
                    QMessageBox::warning(this, "Extraction & Recovery", msg);
                } else if (msg.contains("Recovery status:")) {
                    QMessageBox::information(this, "Extraction & Recovery", msg);
                }
                worker->deleteLater();
                thread->quit();
                thread->wait();
                thread->deleteLater();
            });

    thread->start();
}

#ifdef COMPRESSX_ENABLE_ZIP
void MainWindow::startZipExtract(const QString& zipPath) {
    const QString destDir = QFileDialog::getExistingDirectory(this, "Extract ZIP (extract only) To");
    if (destDir.isEmpty()) return;

    setBusy(true);
    progress_bar_->setRange(0, 0);
    status_label_->setText("Extracting ZIP (extract only)...");

    auto* thread = new QThread(this);
    auto* worker = new ZipExtractWorker(zipPath, destDir);
    worker->moveToThread(thread);

    connect(thread, &QThread::started, worker, &ZipExtractWorker::run);
    connect(worker, &ZipExtractWorker::finished, this,
            [this, thread, worker, zipPath](bool ok, const QString& msg) {
                progress_bar_->setRange(0, 100);
                progress_bar_->setValue(ok ? 100 : 0);
                setBusy(false);
                status_label_->setText(msg);
                history_list_->addItem((ok ? "[OK] ZIP (extract only) " : "[ERR] ZIP ") + zipPath);
                if (!ok) {
                    QMessageBox::warning(this, "ZIP (extract only)", msg);
                }
                worker->deleteLater();
                thread->quit();
                thread->wait();
                thread->deleteLater();
            });

    thread->start();
}
#endif

void MainWindow::onCancelJob() {
    if (active_compress_worker_) {
        active_compress_worker_->requestCancel();
        status_label_->setText("Cancelling...");
    }
}

void MainWindow::setBusy(bool busy) {
    cancel_btn_->setEnabled(busy && active_compress_worker_ != nullptr);
    if (!busy) {
        cancel_btn_->setEnabled(false);
    }
}

} // namespace compressx::gui
