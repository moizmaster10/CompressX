#include "gui/archive_browser.hpp"

#include <QDir>
#include <QFileDialog>
#include <QHBoxLayout>
#include <QMessageBox>
#include <QPushButton>
#include <QVBoxLayout>
#include <unordered_map>

namespace compressx::gui {

ArchiveBrowser::ArchiveBrowser(QWidget* parent) : QWidget(parent) {
    auto* layout = new QVBoxLayout(this);

    header_label_ = new QLabel("No archive loaded.", this);
    header_label_->setObjectName("SectionTitle");
    layout->addWidget(header_label_);

    tree_ = new QTreeWidget(this);
    tree_->setHeaderLabels({"Name", "Size (bytes)", "CRC-32"});
    tree_->setColumnWidth(0, 320);
    layout->addWidget(tree_, 1);

    auto* btn_row = new QHBoxLayout();
    auto* extract_all_btn = new QPushButton("Extract All", this);
    extract_all_btn->setObjectName("PrimaryButton");
    auto* extract_sel_btn = new QPushButton("Extract Selected", this);
    btn_row->addStretch();
    btn_row->addWidget(extract_sel_btn);
    btn_row->addWidget(extract_all_btn);
    layout->addLayout(btn_row);

    connect(extract_all_btn, &QPushButton::clicked, this, &ArchiveBrowser::onExtractAll);
    connect(extract_sel_btn, &QPushButton::clicked, this, &ArchiveBrowser::onExtractSelected);
}

void ArchiveBrowser::setArchive(const QString& archivePath,
                                const std::vector<compressx::archive::FileEntry>& entries) {
    archive_path_ = archivePath;
    header_label_->setText("Archive: " + archivePath);
    tree_->clear();

    std::unordered_map<std::string, QTreeWidgetItem*> folder_nodes;

    for (const auto& fe : entries) {
        const QString full = QString::fromStdString(fe.path);
        const QStringList parts = full.split('/', Qt::SkipEmptyParts);
        QTreeWidgetItem* parent_item = nullptr;
        std::string accum;

        for (int i = 0; i < parts.size(); ++i) {
            if (!accum.empty()) accum += "/";
            accum += parts[i].toStdString();
            const bool is_leaf = (i == parts.size() - 1) && !fe.is_directory();

            if (!is_leaf) {
                auto it = folder_nodes.find(accum);
                if (it == folder_nodes.end()) {
                    auto* item = parent_item ? new QTreeWidgetItem(parent_item) : new QTreeWidgetItem(tree_);
                    item->setText(0, parts[i]);
                    item->setText(1, "<DIR>");
                    item->setData(0, Qt::UserRole, QString::fromStdString(accum + "/"));
                    folder_nodes[accum] = item;
                    parent_item = item;
                } else {
                    parent_item = it->second;
                }
            } else {
                auto* item = parent_item ? new QTreeWidgetItem(parent_item) : new QTreeWidgetItem(tree_);
                item->setText(0, parts[i]);
                item->setText(1, QString::number(fe.orig_size));
                item->setText(2, QString("0x%1").arg(fe.file_crc32, 8, 16, QChar('0')).toUpper());
                item->setData(0, Qt::UserRole, full);
            }
        }
    }
    tree_->expandAll();
}

void ArchiveBrowser::onExtractAll() {
    triggerExtract(QString());
}

void ArchiveBrowser::onExtractSelected() {
    auto* item = tree_->currentItem();
    if (!item) {
        QMessageBox::information(this, "Extract Selected", "Please select a file in the tree.");
        return;
    }
    const QString path = item->data(0, Qt::UserRole).toString();
    if (path.endsWith('/')) {
        QMessageBox::information(this, "Extract Selected", "Select an individual file or use Extract All.");
        return;
    }
    triggerExtract(path);
}

void ArchiveBrowser::triggerExtract(const QString& filterPath) {
    if (archive_path_.isEmpty()) return;
    const QString dest = QFileDialog::getExistingDirectory(this, "Select Extraction Directory");
    if (dest.isEmpty()) return;

    if (!QDir(dest).isEmpty()) {
        const auto ans = QMessageBox::question(
            this,
            "Overwrite Confirmation",
            "Destination directory is not empty. Existing files with matching names may be overwritten. Continue?");
        if (ans != QMessageBox::Yes) return;
    }

    emit extractRequested(archive_path_, dest, filterPath);
}

} // namespace compressx::gui
