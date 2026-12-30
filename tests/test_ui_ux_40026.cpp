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

int main(int argc, char** argv) {
    QApplication app(argc, argv);
    (void)app;
    const QColor white("#FFFFFF"), canvas("#050505"), gold("#FFD700"), red("#FF7777");
    const QColor darkText("#111111");
    const QColor muted("#A3A3A3"), blue("#79B8FF"), green("#6EDAA3"), navy("#17212B");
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

    const auto moraAmber = mora::ui::palette(mora::ui::Theme::Amber);
    assert(QString::fromLatin1(moraAmber.page) == QStringLiteral("#050505"));
    assert(QString::fromLatin1(moraAmber.surface) == QStringLiteral("#141414"));
    assert(QString::fromLatin1(moraAmber.accent) == QStringLiteral("#FFD600"));
    assert(QString::fromLatin1(moraAmber.signal) == QStringLiteral("#E3C36A"));
    assert(ventu::ui_ux::contrastRatio(QColor(moraAmber.ink), QColor(moraAmber.page)) >= 7.0);
    assert(ventu::ui_ux::meetsTextContrast(QColor(moraAmber.onAccent), QColor(moraAmber.accent)));
    assert(ventu::ui_ux::meetsTextContrast(QColor(moraAmber.onSignal), QColor(moraAmber.signal)));
    assert(ventu::ui_ux::meetsTextContrast(QColor(moraAmber.onSecondaryAccent), QColor(moraAmber.secondaryAccent)));
    const std::array<mora::ui::Theme, 5> supportedThemes{
        mora::ui::Theme::Amber, mora::ui::Theme::Light, mora::ui::Theme::Dark,
        mora::ui::Theme::Imperial, mora::ui::Theme::Veles
    };
    for (const auto selected : supportedThemes) {
        const auto palette = mora::ui::palette(selected);
        assert(ventu::ui_ux::contrastRatio(QColor(palette.ink), QColor(palette.page)) >= 4.5);
        assert(ventu::ui_ux::meetsTextContrast(QColor(palette.onAccent), QColor(palette.accent)));
        assert(ventu::ui_ux::meetsTextContrast(QColor(palette.onSignal), QColor(palette.signal)));
        assert(ventu::ui_ux::meetsTextContrast(QColor(palette.onSecondaryAccent), QColor(palette.secondaryAccent)));
    }
    const auto imperial = mora::ui::palette(mora::ui::Theme::Imperial);
    assert(QString::fromLatin1(imperial.page) == QStringLiteral("#050505"));
    assert(QString::fromLatin1(imperial.surface) == QStringLiteral("#141414"));
    assert(QString::fromLatin1(imperial.accent) == QStringLiteral("#FFD600"));
    assert(QString::fromLatin1(imperial.signal) == QStringLiteral("#E3C36A"));
    assert(ventu::ui_ux::contrastRatio(QColor(imperial.ink), QColor(imperial.page)) >= 7.0);
    assert(ventu::ui_ux::meetsTextContrast(QColor(imperial.onAccent), QColor(imperial.accent)));
    assert(ventu::ui_ux::meetsTextContrast(QColor(imperial.onSignal), QColor(imperial.signal)));
    assert(ventu::ui_ux::meetsTextContrast(QColor(imperial.onSecondaryAccent), QColor(imperial.secondaryAccent)));
    const auto moraDark = mora::ui::palette(true);
    const auto moraLight = mora::ui::palette(false);
    assert(QColor(moraDark.page) == QColor("#050505"));
    assert(QColor(moraDark.surface) == QColor("#141414"));
    assert(QColor(moraDark.ink) == QColor("#FFFFFF"));
    assert(QColor(moraDark.accent) == QColor("#FFD600"));
    assert(QColor(moraDark.signal) == QColor("#E3C36A"));
    assert(ventu::ui_ux::meetsTextContrast(QColor(moraDark.onAccent), QColor(moraDark.accent)));
    assert(ventu::ui_ux::meetsTextContrast(QColor(moraDark.onSignal), QColor(moraDark.signal)));
    assert(ventu::ui_ux::contrastRatio(QColor(moraDark.focus), QColor(moraDark.page)) >= 3.0);
    assert(QColor(moraLight.page) == QColor("#F6F5F2"));
    assert(QColor(moraLight.surface) == QColor("#FFFFFF"));
    assert(QColor(moraLight.ink) == QColor("#080808"));
    assert(QColor(moraLight.accent) == QColor("#D6A900"));
    assert(ventu::ui_ux::meetsTextContrast(QColor(moraLight.onAccent), QColor(moraLight.accent)));
    assert(ventu::ui_ux::meetsTextContrast(QColor(moraLight.onSignal), QColor(moraLight.signal)));
    assert(ventu::ui_ux::meetsTextContrast(green, canvas));
    assert(ventu::ui_ux::meetsTextContrast(red, canvas));
    assert(ventu::ui_ux::meetsTextContrast(blue, canvas));
    assert(ventu::ui_ux::meetsTextContrast(muted, canvas));

    // Exercise the real widget defaults used by both the main window and
    // the separately constructed CINEFORGE dialog.
    QWidget root;
    auto* input = new QLineEdit(&root);
    input->setPlaceholderText(QStringLiteral("Scene description"));
    auto* button = new QPushButton(QStringLiteral("Generate pack"), &root);
    auto* combo = new QComboBox(&root);
    combo->addItem(QStringLiteral("Stereo"));
    auto* slider = new QSlider(Qt::Horizontal, &root);
    auto* progress = new QProgressBar(&root);
    auto* label = new QLabel(QStringLiteral("Seed"), &root);
    auto* spin = new QSpinBox(&root);
    label->setBuddy(spin);

    ventu::ui_ux::applyAccessibleDefaults(&root);

    assert(input->accessibleName() == QStringLiteral("Scene description"));
    assert(button->accessibleName() == QStringLiteral("Generate pack"));
    assert(combo->accessibleName() == QStringLiteral("Выбор: Stereo"));
    assert(progress->accessibleName() == QStringLiteral("Ход выполнения операции"));
    assert(spin->accessibleName() == QStringLiteral("Seed"));
    for (const QWidget* control : {static_cast<const QWidget*>(input),
                                   static_cast<const QWidget*>(button),
                                   static_cast<const QWidget*>(combo),
                                   static_cast<const QWidget*>(slider),
                                   static_cast<const QWidget*>(spin)}) {
        assert(control->minimumHeight() >= 44);
        assert(control->focusPolicy() == Qt::StrongFocus);
    }
    return 0;
}
