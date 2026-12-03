#include "gui/compression_dialog.hpp"

#include <QDialogButtonBox>
#include <QDir>
#include <QFileDialog>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QPushButton>
#include <QVBoxLayout>

namespace compressx::gui {

CompressionDialog::CompressionDialog(const QString& defaultDir, QWidget* parent)
    : QDialog(parent) {
    setWindowTitle("Create .cx Archive");
    setMinimumWidth(440);

    auto* main_layout = new QVBoxLayout(this);
    auto* form = new QFormLayout();

    name_edit_ = new QLineEdit("archive.cx", this);
    dest_edit_ = new QLineEdit(defaultDir.isEmpty() ? QDir::homePath() : defaultDir, this);

    auto* dest_row = new QHBoxLayout();
    dest_row->addWidget(dest_edit_);
    auto* browse_btn = new QPushButton("Browse...", this);
    connect(browse_btn, &QPushButton::clicked, this, [this] {
        const QString dir = QFileDialog::getExistingDirectory(this, "Select Destination", dest_edit_->text());
        if (!dir.isEmpty()) dest_edit_->setText(dir);
    });
    dest_row->addWidget(browse_btn);

    mode_combo_ = new QComboBox(this);
    mode_combo_->addItem("Quick (Default)", 0);
    mode_combo_->addItem("Balanced", 1);
    mode_combo_->addItem("Max", 2);

    algo_combo_ = new QComboBox(this);
    algo_combo_->addItem("Auto (Adaptive)", -1);
    algo_combo_->addItem("LZ77", 3);
    algo_combo_->addItem("Huffman", 2);
    algo_combo_->addItem("RLE", 1);
    algo_combo_->addItem("Store", 0);

    block_combo_ = new QComboBox(this);
    block_combo_->addItem("256 KB", 256u * 1024u);
    block_combo_->addItem("512 KB", 512u * 1024u);
    block_combo_->addItem("1 MB (Default)", 1024u * 1024u);
    block_combo_->addItem("2 MB", 2048u * 1024u);
    block_combo_->addItem("4 MB", 4096u * 1024u);
    block_combo_->setCurrentIndex(2);

    protection_combo_ = new QComboBox(this);
    protection_combo_->addItem("Standard (No parity)", 0);
    protection_combo_->addItem("Protected (~5% parity)", 1);
    protection_combo_->addItem("Maximum (~15% parity)", 2);

    form->addRow("Archive Name:", name_edit_);
    form->addRow("Destination:", dest_row);
    form->addRow("Mode:", mode_combo_);
    form->addRow("Algorithm:", algo_combo_);
    form->addRow("Block Size:", block_combo_);
    form->addRow("Protection:", protection_combo_);

    main_layout->addLayout(form);

    auto* buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);
    connect(buttons, &QDialogButtonBox::accepted, this, &QDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
    main_layout->addWidget(buttons);
}

QString CompressionDialog::archivePath() const {
    QString name = name_edit_->text().trimmed();
    if (!name.endsWith(".cx", Qt::CaseInsensitive)) {
        name += ".cx";
    }
    return QDir(dest_edit_->text().trimmed()).filePath(name);
}

std::optional<compressx::core::CompressionMode> CompressionDialog::selectedMode() const {
    if (algo_combo_->currentData().toInt() >= 0) {
        return std::nullopt;
    }
    switch (mode_combo_->currentData().toInt()) {
        case 1: return compressx::core::CompressionMode::Balanced;
        case 2: return compressx::core::CompressionMode::Max;
        default: return compressx::core::CompressionMode::Quick;
    }
}

uint8_t CompressionDialog::selectedAlgoId() const {
    const int val = algo_combo_->currentData().toInt();
    return val < 0 ? 3 : static_cast<uint8_t>(val);
}

uint32_t CompressionDialog::selectedBlockSize() const {
    return static_cast<uint32_t>(block_combo_->currentData().toUInt());
}

compressx::integrity::ProtectionLevel CompressionDialog::selectedProtection() const {
    return static_cast<compressx::integrity::ProtectionLevel>(protection_combo_->currentData().toInt());
}

} // namespace compressx::gui
