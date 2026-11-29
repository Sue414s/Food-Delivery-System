#pragma once

#include <QString>

namespace Style {
inline QString appStyle()
{
    return QStringLiteral(R"(
        QWidget {
            font-family: "Microsoft YaHei", "PingFang SC", sans-serif;
            font-size: 13px;
            color: #1F2937;
        }
        QMainWindow, QDialog {
            background: #F5F7FA;
        }
        QLabel#title {
            font-size: 22px;
            font-weight: 700;
            color: #1F3D2E;
        }
        QLabel#subtitle {
            color: #6B7280;
            font-size: 12px;
        }
        QLabel#sectionTitle {
            font-size: 15px;
            font-weight: 700;
            color: #1F3D2E;
        }
        QLineEdit, QComboBox, QSpinBox, QDoubleSpinBox, QTextEdit {
            min-height: 30px;
            padding: 4px 8px;
            border: 1px solid #D1D5DB;
            border-radius: 6px;
            background: #FFFFFF;
        }
        QLineEdit:focus, QComboBox:focus, QSpinBox:focus, QDoubleSpinBox:focus, QTextEdit:focus {
            border-color: #FF7A00;
        }
        QPushButton {
            min-height: 30px;
            padding: 5px 14px;
            border: 0;
            border-radius: 6px;
            background: #FF7A00;
            color: #FFFFFF;
            font-weight: 600;
        }
        QPushButton:hover {
            background: #E66E00;
        }
        QPushButton:disabled {
            background: #E5E7EB;
            color: #9CA3AF;
        }
        QPushButton[secondary="true"] {
            background: #FFFFFF;
            color: #374151;
            border: 1px solid #D1D5DB;
        }
        QPushButton[secondary="true"]:hover {
            background: #F9FAFB;
        }
        QPushButton[danger="true"] {
            background: #DC2626;
        }
        QTableWidget {
            border: 1px solid #E5E7EB;
            border-radius: 6px;
            background: #FFFFFF;
            gridline-color: #F3F4F6;
            alternate-background-color: #FAFBFC;
        }
        QHeaderView::section {
            padding: 6px;
            border: 0;
            border-bottom: 1px solid #E5E7EB;
            background: #F9FAFB;
            color: #6B7280;
            font-weight: 600;
        }
        QTabWidget::pane {
            border: 1px solid #E5E7EB;
            border-radius: 6px;
            background: #FFFFFF;
        }
        QTabBar::tab {
            padding: 8px 18px;
            margin-right: 4px;
            border-radius: 6px 6px 0 0;
            background: #E5E7EB;
            color: #4B5563;
        }
        QTabBar::tab:selected {
            background: #FF7A00;
            color: #FFFFFF;
            font-weight: 600;
        }
        QGroupBox {
            margin-top: 10px;
            padding: 12px 10px 10px;
            border: 1px solid #E5E7EB;
            border-radius: 8px;
            background: #FFFFFF;
            font-weight: 600;
        }
        QGroupBox::title {
            subcontrol-origin: margin;
            left: 12px;
            padding: 0 4px;
            color: #1F3D2E;
        }
        QStatusBar {
            background: #FFFFFF;
            color: #6B7280;
        }
    )");
}
}
