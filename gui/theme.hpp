#pragma once

#include <QString>

namespace compressx::gui {

inline QString dark_stylesheet() {
    return R"(
        QMainWindow, QDialog {
            background-color: #181a20;
            color: #e6e8ef;
            font-family: "Segoe UI", sans-serif;
            font-size: 13px;
        }
        QWidget#Sidebar {
            background-color: #111318;
            border-right: 1px solid #262933;
        }
        QPushButton#NavButton {
            text-align: left;
            padding: 10px 16px;
            border: none;
            border-radius: 6px;
            color: #9aa0b2;
            background-color: transparent;
            font-weight: 500;
        }
        QPushButton#NavButton:hover {
            background-color: #1e212b;
            color: #ffffff;
        }
        QPushButton#NavButton:checked {
            background-color: #2b59ff;
            color: #ffffff;
        }
        QPushButton {
            background-color: #252834;
            color: #e6e8ef;
            border: 1px solid #343847;
            border-radius: 6px;
            padding: 7px 14px;
        }
        QPushButton:hover {
            background-color: #303444;
        }
        QPushButton#PrimaryButton {
            background-color: #2b59ff;
            border-color: #2b59ff;
            color: #ffffff;
            font-weight: 600;
        }
        QPushButton#PrimaryButton:hover {
            background-color: #3c67ff;
        }
        QListWidget, QTreeWidget, QLineEdit, QComboBox, QSpinBox {
            background-color: #1f222b;
            color: #e6e8ef;
            border: 1px solid #2e3240;
            border-radius: 6px;
            padding: 4px;
        }
        QHeaderView::section {
            background-color: #181a20;
            color: #9aa0b2;
            border: none;
            padding: 6px;
        }
        QProgressBar {
            background-color: #1f222b;
            border: 1px solid #2e3240;
            border-radius: 6px;
            text-align: center;
            color: #ffffff;
            height: 18px;
        }
        QProgressBar::chunk {
            background-color: #2b59ff;
            border-radius: 5px;
        }
        QLabel#SectionTitle {
            font-size: 18px;
            font-weight: 600;
            color: #ffffff;
        }
        QLabel#MutedLabel {
            color: #8f96a8;
        }
    )";
}

} // namespace compressx::gui
