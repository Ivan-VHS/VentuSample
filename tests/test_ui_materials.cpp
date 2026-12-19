#include "mora_theme.hpp"

#include <cassert>
#include <cstring>

static_assert(mora::ui::nativeBackdropAttribute == 38);
static_assert(mora::ui::nativeBackdropMainWindow == 2);
static_assert(mora::ui::spacingBasePx == 4);
static_assert(mora::ui::minimumTargetPx == 44);
static_assert(mora::ui::focusRingWidthPx == 2);
static_assert(mora::ui::feedbackMotionMinMs == 80);
static_assert(mora::ui::feedbackMotionMaxMs == 140);
static_assert(mora::ui::panelMotionMaxMs == 240);
static_assert(mora::ui::contextMotionMaxMs == 380);
static_assert(mora::ui::ecoMotionMaxMs == 80);
static_assert(mora::ui::spacingAt(0) == 4);
static_assert(mora::ui::spacingAt(2) == 12);
static_assert(mora::ui::spacingAt(6) == 48);
static_assert(mora::ui::spacingAt(99) == 48);

int main() {
    const auto lobster = mora::ui::palette(mora::ui::defaultTheme);
    assert(mora::ui::defaultTheme == mora::ui::Theme::LobsterNoir);
    assert(std::strcmp(mora::ui::defaultThemeId, "lobster") == 0);
    assert(std::strcmp(lobster.page, "#0A0809") == 0);
    assert(std::strcmp(lobster.surface, "#200C0C") == 0);
    assert(std::strcmp(lobster.ink, "#FFFFFF") == 0);
    assert(std::strcmp(lobster.secondary, "#FFFFFF") == 0);
    assert(std::strcmp(lobster.muted, "#E95D5B") == 0);
    assert(std::strcmp(lobster.border, "#443D3E") == 0);
    assert(std::strcmp(lobster.accent, "#E95D5B") == 0);
    assert(std::strcmp(lobster.accentHover, "#560E11") == 0);
    assert(std::strcmp(lobster.onAccent, "#0A0809") == 0);
    assert(std::strcmp(lobster.signal, "#560E11") == 0);
    assert(std::strcmp(lobster.onSignal, "#FFFFFF") == 0);
    assert(std::strcmp(lobster.selection, "#560E11") == 0);
    assert(std::strcmp(lobster.focus, "#E95D5B") == 0);
    assert(std::strcmp(lobster.secondaryAccent, "#E95D5B") == 0);
    assert(std::strcmp(lobster.onSecondaryAccent, "#0A0809") == 0);

    const auto light = mora::ui::palette(mora::ui::Theme::Light);
    const auto dark = mora::ui::palette(mora::ui::Theme::Dark);
    const auto imperial = mora::ui::palette(mora::ui::Theme::Imperial);
    const auto amber = mora::ui::palette(mora::ui::Theme::Amber);
    assert(std::strcmp(light.page, "#FCFBF7") == 0);
    assert(std::strcmp(light.accent, "#FFE600") == 0);
    assert(std::strcmp(dark.page, "#050505") == 0);
    assert(std::strcmp(dark.surface, "#141414") == 0);
    assert(std::strcmp(dark.accent, "#FFE600") == 0);
    assert(std::strcmp(imperial.signal, "#FFC400") == 0);
    assert(std::strcmp(amber.accent, "#FFE600") == 0);

    const auto lightByLegacyFlag = mora::ui::palette(false);
    const auto darkByLegacyFlag = mora::ui::palette(true);
    assert(std::strcmp(lightByLegacyFlag.page, light.page) == 0);
    assert(std::strcmp(darkByLegacyFlag.page, dark.page) == 0);
    return 0;
}
