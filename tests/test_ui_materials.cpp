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
    using mora::ui::Theme;
    const auto dark = mora::ui::palette(Theme::Dark);
    const auto light = mora::ui::palette(Theme::Light);
    const auto legacyAmber = mora::ui::palette(Theme::Amber);
    const auto legacyImperial = mora::ui::palette(Theme::Imperial);
    const auto legacyVeles = mora::ui::palette(Theme::Veles);
    const auto lobster = mora::ui::palette(Theme::LobsterNoir);
    const auto moss = mora::ui::palette(Theme::Mosscore);

    assert(std::strcmp(mora::ui::defaultThemeId, "dark") == 0);
    assert(mora::ui::defaultTheme == Theme::Dark);

    assert(std::strcmp(dark.page, "#100C08") == 0);
    assert(std::strcmp(dark.surface, "#21180F") == 0);
    assert(std::strcmp(dark.ink, "#FFF0D6") == 0);
    assert(std::strcmp(dark.accent, "#F2A848") == 0);
    assert(std::strcmp(dark.accentHover, "#FFCA75") == 0);
    assert(std::strcmp(dark.onAccent, "#1B120A") == 0);
    assert(std::strcmp(dark.border, "#59422B") == 0);
    assert(std::strcmp(dark.secondaryAccent, "#4D2A18") == 0);
    assert(std::strcmp(dark.signal, "#8FC7B2") == 0);

    assert(std::strcmp(light.page, "#F7F0E5") == 0);
    assert(std::strcmp(light.surface, "#FFFBF4") == 0);
    assert(std::strcmp(light.ink, "#20170F") == 0);
    assert(std::strcmp(light.accent, "#BC6E31") == 0);
    assert(std::strcmp(light.accentHover, "#D98A45") == 0);
    assert(std::strcmp(light.onAccent, "#20170F") == 0);
    assert(std::strcmp(light.selection, "#F1DFC2") == 0);

    assert(std::strcmp(legacyAmber.page, dark.page) == 0);
    assert(std::strcmp(legacyAmber.accent, dark.accent) == 0);
    assert(std::strcmp(legacyImperial.page, dark.page) == 0);
    assert(std::strcmp(legacyVeles.page, dark.page) == 0);

    assert(lobster.page != nullptr && lobster.accent != nullptr);
    assert(std::strcmp(lobster.accent, "#D3A15E") == 0);
    assert(std::strcmp(lobster.signal, "#779C95") == 0);
    assert(moss.page != nullptr && moss.accent != nullptr);
    assert(std::strcmp(moss.accent, "#8F9B63") == 0);
    assert(std::strcmp(moss.signal, "#698E83") == 0);

    const auto fromBoolDark = mora::ui::palette(true);
    const auto fromBoolLight = mora::ui::palette(false);
    assert(std::strcmp(fromBoolDark.accent, dark.accent) == 0);
    assert(std::strcmp(fromBoolLight.accent, light.accent) == 0);

    const auto amber = mora::ui::palette(mora::ui::Theme::Amber);
    const auto defaultPalette = mora::ui::palette(mora::ui::defaultTheme);
    assert(std::strcmp(mora::ui::defaultThemeId, "imperial") == 0);
    assert(std::strcmp(defaultPalette.page, "#0C0B09") == 0);
    assert(std::strcmp(defaultPalette.surface, "#181511") == 0);
    assert(std::strcmp(defaultPalette.ink, "#F3EDE4") == 0);
    assert(std::strcmp(defaultPalette.accent, "#E8BE76") == 0);
    assert(std::strcmp(defaultPalette.onAccent, "#21180F") == 0);
    const auto lightByEnum = mora::ui::palette(mora::ui::Theme::Light);
    const auto darkByEnum = mora::ui::palette(mora::ui::Theme::Dark);
    assert(light.page != nullptr && dark.page != nullptr && amber.page != nullptr);
    assert(light.accent != nullptr && dark.accent != nullptr && amber.accent != nullptr);
    assert(std::strcmp(light.page, "#F1EAE0") == 0);
    assert(std::strcmp(dark.page, "#0C0B09") == 0);
    assert(std::strcmp(amber.accent, "#E8BE76") == 0);
    assert(std::strcmp(lightByEnum.accent, "#80502C") == 0);
    assert(std::strcmp(darkByEnum.accent, "#E8BE76") == 0);
    assert(std::strcmp(amber.signal, "#E8897D") == 0);
    assert(std::strcmp(dark.focus, "#E8BE76") == 0);
    assert(std::strcmp(amber.onAccent, "#21180F") == 0);
    assert(std::strcmp(defaultPalette.secondaryAccent, "#78B5AC") == 0);
    assert(std::strcmp(defaultPalette.signal, "#E8897D") == 0);
    return 0;
}
