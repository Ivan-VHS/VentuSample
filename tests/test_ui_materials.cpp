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

    const auto amber = mora::ui::palette(mora::ui::Theme::Amber);
    const auto defaultPalette = mora::ui::palette(mora::ui::defaultTheme);
    assert(std::strcmp(mora::ui::defaultThemeId, "triad-1-volcanic-amber") == 0);
    assert(std::strcmp(defaultPalette.page, "#0A0B0E") == 0);
    assert(std::strcmp(defaultPalette.surface, "#212225") == 0);
    assert(std::strcmp(defaultPalette.ink, "#FFFFFF") == 0);
    assert(std::strcmp(defaultPalette.accent, "#FFB800") == 0);
    assert(std::strcmp(defaultPalette.onAccent, "#000000") == 0);
    const auto triad4 = mora::ui::palette(mora::ui::Theme::Triad4);
    const auto triad7 = mora::ui::palette(mora::ui::Theme::Triad7);
    assert(std::strcmp(triad4.page, "#F8FAFC") == 0);
    assert(std::strcmp(triad4.accent, "#0066FF") == 0);
    assert(std::strcmp(triad7.page, "#06121E") == 0);
    assert(std::strcmp(triad7.accent, "#00E5A8") == 0);
    const auto lightByEnum = mora::ui::palette(mora::ui::Theme::Light);
    const auto darkByEnum = mora::ui::palette(mora::ui::Theme::Dark);
    assert(light.page != nullptr && dark.page != nullptr && legacyAmberAlias.page != nullptr);
    assert(light.accent != nullptr && dark.accent != nullptr && legacyAmberAlias.accent != nullptr);
    assert(std::strcmp(light.page, "#F2F6FA") == 0);
    assert(std::strcmp(dark.page, "#0B1018") == 0);
    assert(std::strcmp(legacyAmberAlias.page, dark.page) == 0);
    assert(std::strcmp(lightByEnum.accent, "#5B43B5") == 0);
    assert(std::strcmp(darkByEnum.accent, "#A78BFA") == 0);
    assert(std::strcmp(legacyAmberAlias.accent, dark.accent) == 0);
    assert(std::strcmp(dark.signal, "#FF8EAC") == 0);
    assert(std::strcmp(dark.focus, "#6CD9C2") == 0);
    return 0;
}
