#pragma once

#include <QLabel>
#include <QString>
#include <QTreeWidget>
#include <QWidget>
#include <vector>

#include "archive/archive_index.hpp"

namespace compressx::gui {

class ArchiveBrowser : public QWidget {
    Q_OBJECT
public:
    explicit ArchiveBrowser(QWidget* parent = nullptr);

    void setArchive(const QString& archivePath, const std::vector<compressx::archive::FileEntry>& entries);

signals:
    void extractRequested(const QString& archivePath, const QString& destDir, const QString& filterPath);

private slots:
    void onExtractAll();
    void onExtractSelected();

private:
    QString archive_path_;
    QLabel* header_label_ = nullptr;
    QTreeWidget* tree_ = nullptr;

    void triggerExtract(const QString& filterPath);
};

} // namespace compressx::gui
