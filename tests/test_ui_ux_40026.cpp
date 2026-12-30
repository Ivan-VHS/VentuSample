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
    assert(ventu::ui_ux::clampFontSize(12) == 12);
    assert(ventu::ui_ux::clampFontSize(2) == 9);
    assert(ventu::ui_ux::clampFontSize(16) == 16);
    assert(ventu::ui_ux::clampFontSize(48) == 18);

    const auto light = mora::ui::palette(mora::ui::Theme::Light);
    const auto dark = mora::ui::palette(mora::ui::Theme::Dark);
    const auto legacyAmberAlias = mora::ui::palette(mora::ui::Theme::Amber);
    assert(QColor(light.page) == QColor("#F2F6FA"));
    assert(QColor(light.accent) == QColor("#5B43B5"));
    assert(QColor(light.onAccent) == QColor("#FFFFFF"));
    assert(QColor(dark.page) == QColor("#0B1018"));
    assert(QColor(dark.surface) == QColor("#141D29"));
    assert(QColor(dark.accent) == QColor("#A78BFA"));
    assert(QColor(dark.signal) == QColor("#FF8EAC"));
    assert(QColor(legacyAmberAlias.page) == QColor(dark.page));
    assert(QColor(legacyAmberAlias.accent) == QColor(dark.accent));

    assert(ventu::ui_ux::meetsTextContrast(QColor(light.ink), QColor(light.page)));
    assert(ventu::ui_ux::meetsTextContrast(QColor(light.secondary), QColor(light.page)));
    assert(ventu::ui_ux::meetsTextContrast(QColor(light.muted), QColor(light.page)));
    assert(ventu::ui_ux::contrastRatio(QColor(light.focus), QColor(light.page)) >= 3.0);
    assert(ventu::ui_ux::meetsTextContrast(QColor(light.onAccent), QColor(light.accent)));
    assert(ventu::ui_ux::meetsTextContrast(QColor(light.onSignal), QColor(light.signal)));
    assert(ventu::ui_ux::meetsTextContrast(QColor(dark.ink), QColor(dark.page)));
    assert(ventu::ui_ux::meetsTextContrast(QColor(dark.secondary), QColor(dark.page)));
    assert(ventu::ui_ux::meetsTextContrast(QColor(dark.muted), QColor(dark.page)));
    assert(ventu::ui_ux::contrastRatio(QColor(dark.focus), QColor(dark.page)) >= 3.0);
    assert(ventu::ui_ux::meetsTextContrast(QColor(dark.onAccent), QColor(dark.accent)));
    assert(ventu::ui_ux::meetsTextContrast(QColor(dark.onSignal), QColor(dark.signal)));

    assert(ventu::ui_ux::meetsTextContrast(green, canvas));
    assert(ventu::ui_ux::meetsTextContrast(red, canvas));
    assert(ventu::ui_ux::meetsTextContrast(blue, canvas));
    assert(ventu::ui_ux::meetsTextContrast(muted, canvas));
    return 0;
}
