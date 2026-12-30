#include "ui_ux.hpp"

#include <QApplication>
#include <QAbstractButton>
#include <QAbstractSlider>
#include <QAbstractSpinBox>
#include <QComboBox>
#include <QLabel>
#include <QLineEdit>
#include <QProgressBar>

#include <algorithm>
#include <cmath>

namespace ventu::ui_ux {
namespace {

double linearChannel(double value) {
    const double channel = std::clamp(value, 0.0, 1.0);
    return channel <= 0.04045
        ? channel / 12.92
        : std::pow((channel + 0.055) / 1.055, 2.4);
}

double luminance(const QColor& color) {
    return 0.2126 * linearChannel(color.redF())
         + 0.7152 * linearChannel(color.greenF())
         + 0.0722 * linearChannel(color.blueF());
}

void setNameIfMissing(QWidget* widget, const QString& name) {
    if (widget && widget->accessibleName().trimmed().isEmpty()
        && !name.trimmed().isEmpty()) {
        widget->setAccessibleName(name.trimmed());
    }
}

} // namespace

double contrastRatio(const QColor& foreground, const QColor& background) {
    if (!foreground.isValid() || !background.isValid()) return 0.0;
    const double first = luminance(foreground);
    const double second = luminance(background);
    const double lighter = std::max(first, second);
    const double darker = std::min(first, second);
    return (lighter + 0.05) / (darker + 0.05);
}

bool meetsTextContrast(const QColor& foreground, const QColor& background,
                       bool largeText) {
    return contrastRatio(foreground, background) >= (largeText ? 3.0 : 4.5);
}

int clampFontSize(int value) {
    return std::cvoid applyApplicationTheme(QApplication& application) {
    application.setStyleSheet(QStringLiteral(R"QSS(
        QWidget {
            background-color: #080808;
            color: #F7F7F3;
            selection-background-color: #3A3100;
            selection-color: #FFFFFF;
            font-family: "Segoe UI";
        }
        QMainWindow, QDialog, QWizard { background-color: #080808; }
        QLabel { background: transparent; color: #F7F7F3; }
        QFrame, QGroupBox {
            background-color: #111111;
            color: #F7F7F3;
            border: 1px solid #303030;
            border-radius: 10px;
        }
        QGroupBox { margin-top: 14px; padding: 14px 10px 10px; }
        QGroupBox::title { subcontrol-origin: margin; left: 12px; padding: 0 6px; color: #FFE600; }
        QLineEdit, QComboBox, QSpinBox, QDoubleSpinBox, QDateEdit, QTimeEdit,
        QDateTimeEdit, QPlainTextEdit, QTextEdit, QListView, QTreeView, QTableView {
            min-height: 34px;
            padding: 6px 9px;
            color: #F7F7F3;
            background-color: #0B0B0B;
            border: 1px solid #4A4A45;
            border-radius: 7px;
        }
        QLineEdit:focus, QComboBox:focus, QSpinBox:focus, QDoubleSpinBox:focus,
        QDateEdit:focus, QTimeEdit:focus, QDateTimeEdit:focus,
        QPlainTextEdit:focus, QTextEdit:focus { border: 2px solid #FFF26B; }
        QPushButton, QToolButton {
            min-height: 36px;
            padding: 7px 13px;
            color: #F7F7F3;
            background-color: #1B1B1B;
            border: 1px solid #4A4A45;
            border-radius: 7px;
            font-weight: 600;
        }
        QPushButton:hover, QToolButton:hover {
            color: #FFE600;
            background-color: #25220C;
            border-color: #FFE600;
        }
        QPushButton:pressed, QToolButton:pressed, QPushButton:default {
            color: #080808;
            background-color: #FFE600;
            border-color: #FFE600;
        }
        QPushButton:disabled, QToolButton:disabled {
            color: #777772;
            background-color: #141414;
            border-color: #303030;
        }
        QTabWidget::pane { border: 1px solid #303030; border-radius: 8px; background: #111111; }
        QTabBar::tab { min-height: 34px; padding: 7px 13px; color: #A5A5A0; background: #101010; border: 1px solid #303030; }
        QTabBar::tab:selected { color: #FFE600; background: #1B1B1B; border-bottom-color: #FFE600; }
        QHeaderView::section { padding: 8px; color: #FFE600; background: #171717; border: 0; border-bottom: 1px solid #4A4A45; }
        QTableView::item:selected, QTreeView::item:selected, QListView::item:selected { color: #FFE600; background: #302900; }
        QProgressBar { min-height: 12px; color: #F7F7F3; background: #191919; border: 1px solid #303030; border-radius: 5px; text-align: center; }
        QProgressBar::chunk { background: #FFE600; border-radius: 4px; }
        QMenu { padding: 5px; color: #F7F7F3; background: #141414; border: 1px solid #4A4A45; }
        QMenu::item { padding: 8px 22px 8px 12px; }
        QMenu::item:selected { color: #FFE600; background: #25220C; }
        QToolTip { padding: 5px 8px; color: #F7F7F3; background: #1B1B1B; border: 1px solid #4A4A45; }
    )QSS"));
}

lamp(value, 12, 22);
}

void applyAccessibleDefaults(QWidget* root) {
    if (!root) return;

    // Label buddies provide a stable accessible name for adjacent native controls.
    const auto labels = root->findChildren<QLabel*>();
    for (auto* label : labels) {
        if (label && label->buddy()) {
            setNameIfMissing(label->buddy(), label->text());
        }
    }

    const auto widgets = root->findChildren<QWidget*>();
    for (auto* widget : widgets) {
        if (!widget) continue;

        if (auto* button = qobject_cast<QAbstractButton*>(widget)) {
            setNameIfMissing(button, button->text());
            if (button->minimumHeight() < 44) button->setMinimumHeight(44);
            button->setFocusPolicy(Qt::StrongFocus);
            if (button->toolTip().isEmpty() && !button->text().isEmpty())
                button->setToolTip(button->text());
        } else if (auto* edit = qobject_cast<QLineEdit*>(widget)) {
            setNameIfMissing(edit, edit->placeholderText());
            if (edit->minimumHeight() < 44) edit->setMinimumHeight(44);
            edit->setFocusPolicy(Qt::StrongFocus);
        } else if (auto* combo = qobject_cast<QComboBox*>(widget)) {
            setNameIfMissing(combo, combo->currentText().isEmpty()
                ? QStringLiteral("Выбор параметра")
                : QStringLiteral("Выбор: %1").arg(combo->currentText()));
            if (combo->minimumHeight() < 44) combo->setMinimumHeight(44);
            combo->setFocusPolicy(Qt::StrongFocus);
        } else if (auto* spin = qobject_cast<QAbstractSpinBox*>(widget)) {
            setNameIfMissing(spin, QStringLiteral("Числовой параметр"));
            if (spin->minimumHeight() < 44) spin->setMinimumHeight(44);
            spin->setFocusPolicy(Qt::StrongFocus);
        } else if (auto* slider = qobject_cast<QAbstractSlider*>(widget)) {
            setNameIfMissing(slider, QStringLiteral("Параметр"));
            if (slider->minimumHeight() < 44) slider->setMinimumHeight(44);
            slider->setFocusPolicy(Qt::StrongFocus);
        } else if (auto* progress = qobject_cast<QProgressBar*>(widget)) {
            setNameIfMissing(progress, QStringLiteral("Ход выполнения операции"));
        }
    }
}

} // namespace ventu::ui_ux
