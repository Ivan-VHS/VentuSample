#include "ui_ux.hpp"
#include "../src/mora_theme.hpp"

#include <QApplication>
#include <QColor>
#include <QComboBox>
#include <QLabel>
#include <QLineEdit>
#include <QProgressBar>
#include <QPushButton>
#include <QSlider>
#include <QSpinBox>
#include <QVBoxLayout>
#include <QWidget>

#include <array>
#include <cassert>
#include <cmath>

int main() {
    const QColor white("#FFFFFF"), canvas("#050505"), gold("#FFD700");
    const QColor red("#FF7777"), navy("#0A1F2F"), darkText("#080808");
    const QColor muted("#A3A3A3"), blue("#79B8FF"), green("#6EDAA3");
    assert(ventu::ui_ux::meetsTextContrast(white, canvas));
    assert(ventu::ui_ux::meetsTextContrast(darkText, gold));
    assert(!ventu::ui_ux::meetsTextContrast(QColor("#808080"), white));
    assert(ventu::ui_ux::meetsTextContrast(QColor("#808080"), white, true));
    assert(ventu::ui_ux::contrastRatio(QColor(), white) == 0.0);
    assert(std::isfinite(ventu::ui_ux::contrastRatio(white, navy)));
    assert(ventu::ui_ux::clampFontSize(14) == 14);
    assert(ventu::ui_ux::clampFontSize(2) == 12);
    assert(ventu::ui_ux::clampFontSize(11) == 12);
    assert(ventu::ui_ux::clampFontSize(22) == 22);
    assert(ventu::ui_ux::clampFontSize(48) == 22);

    assert(ventu::ui_ux::meetsTextContrast(green, canvas));
    assert(ventu::ui_ux::meetsTextContrast(red, canvas));
    assert(ventu::ui_ux::meetsTextContrast(blue, canvas));
    assert(ventu::ui_ux::meetsTextContrast(muted, canvas));
    return 0;
}
