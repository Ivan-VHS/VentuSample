#include "ui_ux.hpp"
#include "../src/mora_theme.hpp"

#include <QColor>

#include <cassert>
#include <cmath>

int main() {
    const QColor white("#FFFFFF");
    const QColor canvas("#0A0809");
    const QColor coral("#E95D5B");
    const QColor bordeaux("#560E11");
    const QColor ink("#0A0809");

    assert(ventu::ui_ux::meetsTextContrast(white, canvas));
    assert(ventu::ui_ux::meetsTextContrast(ink, coral));
    assert(ventu::ui_ux::meetsTextContrast(white, bordeaux));
    assert(!ventu::ui_ux::meetsTextContrast(QColor("#808080"), white));
    assert(ventu::ui_ux::meetsTextContrast(QColor("#808080"), white, true));
    assert(ventu::ui_ux::contrastRatio(QColor(), white) == 0.0);
    assert(std::isfinite(ventu::ui_ux::contrastRatio(white, QColor("#443D3E"))));

    assert(ventu::ui_ux::clampFontSize(50) == 18);
    assert(ventu::ui_ux::clampFontSize(2) == 9);
    assert(ventu::ui_ux::clampFontSize(7) == 9);
    assert(ventu::ui_ux::clampFontSize(14) == 14);
    assert(ventu::ui_ux::clampFontSize(18) == 18);
    assert(ventu::ui_ux::clampFontSize(100) == 18);

    const auto lobster = mora::ui::palette(mora::ui::Theme::LobsterNoir);
    assert(ventu::ui_ux::contrastRatio(QColor(lobster.ink), QColor(lobster.page)) >= 7.0);
    assert(ventu::ui_ux::meetsTextContrast(QColor(lobster.onAccent), QColor(lobster.accent)));
    assert(ventu::ui_ux::meetsTextContrast(QColor(lobster.onSignal), QColor(lobster.signal)));
    assert(ventu::ui_ux::contrastRatio(QColor(lobster.focus), QColor(lobster.page)) >= 3.0);

    const auto light = mora::ui::palette(mora::ui::Theme::Light);
    const auto dark = mora::ui::palette(mora::ui::Theme::Dark);
    const auto imperial = mora::ui::palette(mora::ui::Theme::Imperial);
    const auto amber = mora::ui::palette(mora::ui::Theme::Amber);
    assert(QString::fromLatin1(light.page) == QStringLiteral("#FCFBF7"));
    assert(QString::fromLatin1(light.accent) == QStringLiteral("#FFE600"));
    assert(QString::fromLatin1(dark.page) == QStringLiteral("#050505"));
    assert(QString::fromLatin1(dark.surface) == QStringLiteral("#141414"));
    assert(QString::fromLatin1(dark.accent) == QStringLiteral("#FFE600"));
    assert(ventu::ui_ux::meetsTextContrast(QColor(dark.onAccent), QColor(dark.accent)));
    assert(ventu::ui_ux::meetsTextContrast(QColor(dark.onSignal), QColor(dark.signal)));
    assert(ventu::ui_ux::meetsTextContrast(QColor(amber.onSecondaryAccent), QColor(amber.secondaryAccent)));
    assert(QString::fromLatin1(imperial.signal) == QStringLiteral("#FFC400"));
    assert(ventu::ui_ux::contrastRatio(QColor(imperial.ink), QColor(imperial.page)) >= 7.0);
    assert(ventu::ui_ux::contrastRatio(QColor("#E95D5B"), QColor("#0A0809")) >= 4.5);
    assert(ventu::ui_ux::contrastRatio(QColor("#FFFFFF"), QColor("#560E11")) >= 4.5);
    return 0;
}
