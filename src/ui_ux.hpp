#pragma once

#include <QApplication>
#include <QColor>
#include <QWidget>

namespace ventu::ui_ux {

inline constexpr int minimumInteractiveTargetPx = 44;

double contrastRatio(const QColor& foreground, const QColor& background);
bool meetsTextContrast(const QColor& foreground, const QColor& background,
                       bool largeText = false);
void applyApplicationTheme(QApplication& application);
void applyAccessibleDefaults(QWidget* root);
int clampFontSize(int value);

} // namespace ventu::ui_ux
