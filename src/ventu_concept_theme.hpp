#pragma once

#include "mora_theme.hpp"

#include <QString>

namespace ventu::ui_theme {

/*
 * Shared Qt surface system for VentuSample.
 * This stylesheet changes presentation only; widgets keep their original
 * signals, data, object names, actions and accessibility contracts.
 */
inline QString conceptStyleSheet(const mora::ui::Palette& colors) {
    const QString page = QString::fromLatin1(colors.page);
    const QString surface = QString::fromLatin1(colors.surface);
    const QString ink = QString::fromLatin1(colors.ink);
    const QString muted = QString::fromLatin1(colors.muted);
    const QString border = QString::fromLatin1(colors.border);
    const QString accent = QString::fromLatin1(colors.accent);
    const QString accentHover = QString::fromLatin1(colors.accentHover);
    const QString onAccent = QString::fromLatin1(colors.onAccent);
    const QString selection = QString::fromLatin1(colors.selection);
    const QString focus = QString::fromLatin1(colors.focus);

    return QStringLiteral(R"QSS(
        QWidget {
            color: %1;
            font-family: "Inter", "SF Pro Text", "Segoe UI Variable", "Segoe UI", "Noto Sans", "Ubuntu", Arial, sans-serif;
        }
        QMainWindow, QDialog {
            background: %2;
            color: %1;
        }
        QMenuBar {
            background: %2;
            color: %1;
            border: 0;
            border-bottom: 1px solid %3;
            padding: 5px 8px;
        }
        QMenuBar::item {
            padding: 8px 12px;
            margin: 2px;
            border-radius: 8px;
            background: transparent;
        }
        QMenuBar::item:selected { background: %4; color: %1; }
        QMenu {
            background: %5;
            color: %1;
            border: 1px solid %3;
            border-radius: 10px;
            padding: 6px;
        }
        QMenu::item {
            min-height: 28px;
            padding: 7px 28px;
            border-radius: 6px;
        }
        QMenu::item:selected { background: %4; color: %1; }
        QStatusBar {
            color: %6;
            background: %2;
            border-top: 1px solid %3;
        }
        QFrame#shellNavigation, QFrame#shellInspector {
            background: qlineargradient(x1:0, y1:0, x2:0, y2:1,
                stop:0 %5, stop:1 %2);
            border: 1px solid %3;
            border-top-color: %7;
            border-radius: 14px;
        }
        QFrame#studioCommandBar {
            background: qlineargradient(x1:0, y1:0, x2:0, y2:1,
                stop:0 %5, stop:1 %2);
            border: 1px solid %3;
            border-top-color: %7;
            border-radius: 11px;
        }
        QLabel#brandTitle {
            color: %7;
            font-family: "Inter", "SF Pro Display", "Segoe UI Variable", "Segoe UI", "Noto Sans", "Ubuntu", sans-serif;
            font-size: 22pt;
            font-weight: 800;
            letter-spacing: -0.5px;
        }
        QLabel#brandSubtitle, QLabel#fieldLabel {
            color: %6;
            font-family: "IBM Plex Mono", "SF Mono", "Cascadia Code", "Cascadia Mono", Consolas, "DejaVu Sans Mono", monospace;
            font-size: 9pt;
            font-weight: 700;
            letter-spacing: 0.7px;
        }
        QLabel#heroTitle { color: %1; font-size: 20pt; font-weight: 750; }
        QLabel#heroSubtitle, QLabel#mutedText { color: %6; }
        QLabel#instrumentReadout {
            color: %7;
            background: %5;
            border: 1px solid %3;
            border-radius: 9px;
            padding: 4px 8px;
            font-family: "SF Mono", "Cascadia Code", "Cascadia Mono", Consolas, "DejaVu Sans Mono", monospace;
            font-size: 10pt;
            font-weight: 750;
        }
        QLabel#statusPill, QLabel#beatIndicator, QLabel#paletteBadge {
            color: %8;
            background: %7;
            border: 1px solid %7;
            border-radius: 8px;
            padding: 6px 10px;
            font-size: 9pt;
            font-weight: 800;
        }
        QLabel#inspectorValue { color: %1; font-weight: 650; }
        QGroupBox {
            color: %1;
            background: %5;
            border: 1px solid %3;
            border-radius: 14px;
            margin-top: 13px;
            padding: 18px 14px 14px;
            font-weight: 650;
        }
        QGroupBox::title {
            subcontrol-origin: margin;
            left: 14px;
            padding: 0 7px;
            color: %6;
            background: %2;
            font-size: 9pt;
            font-weight: 750;
        }
        QLineEdit, QComboBox, QSpinBox, QDoubleSpinBox, QDateEdit,
        QTimeEdit, QDateTimeEdit, QPlainTextEdit, QTextEdit,
        QListWidget, QTreeWidget, QTableView, QTableWidget {
            color: %1;
            background: %5;
            border: 1px solid %3;
            border-radius: 9px;
            padding: 7px 10px;
            selection-background-color: %9;
            selection-color: %1;
        }
        QLineEdit:focus, QComboBox:focus, QSpinBox:focus,
        QDoubleSpinBox:focus, QPlainTextEdit:focus, QTextEdit:focus,
        QListWidget:focus, QTreeWidget:focus, QTableView:focus,
        QTableWidget:focus {
            border: 1px solid %10;
        }
        QComboBox::drop-down, QDateEdit::drop-down, QTimeEdit::drop-down,
        QDateTimeEdit::drop-down {
            width: 28px;
            border: 0;
            border-left: 1px solid %3;
            background: transparent;
        }
        QAbstractItemView {
            color: %1;
            background: %5;
            border: 1px solid %3;
            selection-background-color: %9;
            selection-color: %1;
            outline: 0;
        }
        QListWidget::item, QTreeWidget::item { min-height: 28px; padding: 5px 7px; }
        QListWidget::item:selected, QTreeWidget::item:selected {
            color: %1;
            background: %9;
            border-radius: 5px;
        }
        QTreeWidget::branch { background: transparent; }
        QTableView, QTableWidget {
            gridline-color: transparent;
            alternate-background-color: %5;
        }
        QTableView::item, QTableWidget::item { border: 0; padding: 6px; }
        QHeaderView::section {
            color: %6;
            background: %5;
            border: 0;
            border-bottom: 1px solid %3;
            padding: 9px 11px;
            font-size: 9pt;
            font-weight: 750;
        }
        QPushButton {
            color: %1;
            background: %5;
            border: 1px solid %3;
            border-radius: 9px;
            padding: 9px 15px;
            min-height: 24px;
            font-weight: 650;
        }
        QPushButton:hover {
            color: %7;
            background: %4;
            border-color: %7;
        }
        QPushButton:pressed { background: %3; }
        QPushButton:disabled {
            color: %6;
            background: %2;
            border-color: %3;
        }
        QPushButton#primaryButton, QPushButton#primaryAction {
            color: %8;
            background: %7;
            border: 1px solid %7;
            font-weight: 800;
        }
        QPushButton#primaryButton:hover, QPushButton#primaryAction:hover {
            color: %8;
            background: %11;
            border-color: %11;
        }
        QPushButton#dangerButton {
            color: %1;
            background: %5;
            border: 1px solid %3;
        }
        QPushButton#dangerButton:hover {
            color: %1;
            border-color: %10;
            background: %4;
        }
        QTabWidget::pane {
            background: %2;
            border: 1px solid %3;
            border-radius: 12px;
            top: -1px;
        }
        QTabBar::tab {
            color: %6;
            background: %5;
            border: 1px solid %3;
            border-bottom: 2px solid transparent;
            border-top-left-radius: 9px;
            border-top-right-radius: 9px;
            padding: 10px 16px;
            margin-right: 4px;
        }
        QTabBar::tab:hover { color: %1; border-color: %7; }
        QTabBar::tab:selected {
            color: %1;
            background: %2;
            border-color: %3;
            border-bottom: 2px solid %7;
            font-weight: 750;
        }
        QSlider::groove:horizontal {
            height: 6px;
            background: %3;
            border-radius: 3px;
        }
        QSlider::sub-page:horizontal { background: %7; border-radius: 3px; }
        QSlider::handle:horizontal {
            width: 16px;
            margin: -6px 0;
            border-radius: 8px;
            background: %1;
            border: 2px solid %7;
        }
        QCheckBox { spacing: 9px; padding: 3px; }
        QCheckBox::indicator {
            width: 20px;
            height: 20px;
            border-radius: 6px;
            background: %5;
            border: 1px solid %3;
        }
        QCheckBox::indicator:checked {
            background: %7;
            border-color: %7;
        }
        QCheckBox#materialToggle {
            background: transparent;
            border: 0;
            spacing: 10px;
            padding: 4px 2px;
            min-height: 30px;
        }
        QCheckBox#materialToggle::indicator,
        QCheckBox#materialToggle::indicator:checked,
        QCheckBox#materialToggle::indicator:unchecked,
        QCheckBox#materialToggle::indicator:disabled {
            width: 42px;
            height: 24px;
            background: transparent;
            border: 0;
        }
        QProgressBar {
            color: %1;
            background: %5;
            border: 1px solid %3;
            border-radius: 6px;
            min-height: 10px;
            text-align: center;
        }
        QProgressBar::chunk { background: %7; border-radius: 5px; }
        QSplitter::handle { background: %3; }
        QSplitter::handle:hover { background: %7; }
        QScrollBar:vertical {
            width: 10px;
            background: transparent;
            margin: 2px;
        }
        QScrollBar::handle:vertical {
            min-height: 28px;
            border-radius: 5px;
            background: %3;
        }
        QScrollBar::handle:vertical:hover { background: %7; }
        QScrollBar:horizontal {
            height: 10px;
            background: transparent;
            margin: 2px;
        }
        QScrollBar::handle:horizontal {
            min-width: 28px;
            border-radius: 5px;
            background: %3;
        }
        QScrollBar::handle:horizontal:hover { background: %7; }
        QScrollBar::add-line, QScrollBar::sub-line { width: 0; height: 0; }
        QPushButton:focus, QCheckBox:focus, QRadioButton:focus,
        QTabBar::tab:focus {
            border: 2px solid %10;
        }
        QToolTip {
            color: %1;
            background: %5;
            border: 1px solid %3;
            border-radius: 7px;
            padding: 7px 9px;
        }
    )QSS")
        .arg(ink)
        .arg(page)
        .arg(border)
        .arg(selection)
        .arg(surface)
        .arg(muted)
        .arg(accent)
        .arg(onAccent)
        .arg(selection)
        .arg(focus)
        .arg(accentHover);
}

} // namespace ventu::ui_theme
