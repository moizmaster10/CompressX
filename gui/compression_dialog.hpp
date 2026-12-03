#pragma once

#include <QCheckBox>
#include <QComboBox>
#include <QDialog>
#include <QLineEdit>
#include <QString>
#include <cstdint>
#include <optional>

#include "core/adaptive_selector.hpp"
#include "integrity/recovery_manager.hpp"

namespace compressx::gui {

class CompressionDialog : public QDialog {
    Q_OBJECT
public:
    explicit CompressionDialog(const QString& defaultDir, QWidget* parent = nullptr);

    QString archivePath() const;
    std::optional<compressx::core::CompressionMode> selectedMode() const;
    uint8_t selectedAlgoId() const;
    uint32_t selectedBlockSize() const;
    compressx::integrity::ProtectionLevel selectedProtection() const;

private:
    QLineEdit* name_edit_ = nullptr;
    QLineEdit* dest_edit_ = nullptr;
    QComboBox* mode_combo_ = nullptr;
    QComboBox* algo_combo_ = nullptr;
    QComboBox* block_combo_ = nullptr;
    QComboBox* protection_combo_ = nullptr;
};

} // namespace compressx::gui
