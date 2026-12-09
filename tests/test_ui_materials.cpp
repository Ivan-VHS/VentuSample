#include "mora_theme.hpp"

#include <cassert>
#include <cstring>

static_assert(mora::ui::nativeBackdropAttribute == 38);
static_assert(mora::ui::nativeBackdropMainWindow == 2);

int main() {
    const auto light = mora::ui::palette(false);
    const auto dark = mora::ui::palette(true);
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

    const auto amber = mora::ui::palette(mora::ui::Theme::Amber);
    const auto defaultPalette = mora::ui::palette(mora::ui::defaultTheme);
    assert(std::strcmp(mora::ui::defaultThemeId, "imperial") == 0);
    assert(std::strcmp(defaultPalette.page, "#050507") == 0);
    assert(std::strcmp(defaultPalette.surface, "#101116") == 0);
    assert(std::strcmp(defaultPalette.ink, "#FFFFFF") == 0);
    assert(std::strcmp(defaultPalette.accent, "#FFD600") == 0);
    assert(std::strcmp(defaultPalette.onAccent, "#050507") == 0);
    assert(std::strcmp(defaultPalette.secondary, "#F2F3F5") == 0);
    assert(std::strcmp(defaultPalette.muted, "#A1A6B3") == 0);
    assert(std::strcmp(defaultPalette.border, "#1E2028") == 0);
    assert(std::strcmp(defaultPalette.accentHover, "#FFF07A") == 0);
    assert(std::strcmp(defaultPalette.selection, "#B88600") == 0);
    assert(std::strcmp(mora::ui::brandScale.black1, "#050507") == 0);
    assert(std::strcmp(mora::ui::brandScale.black2, "#101116") == 0);
    assert(std::strcmp(mora::ui::brandScale.black3, "#1E2028") == 0);
    assert(std::strcmp(mora::ui::brandScale.yellow1, "#FFD600") == 0);
    assert(std::strcmp(mora::ui::brandScale.yellow2, "#FFF07A") == 0);
    assert(std::strcmp(mora::ui::brandScale.yellow3, "#B88600") == 0);
    assert(std::strcmp(mora::ui::brandScale.white1, "#FFFFFF") == 0);
    assert(std::strcmp(mora::ui::brandScale.white2, "#F2F3F5") == 0);
    assert(std::strcmp(mora::ui::brandScale.white3, "#A1A6B3") == 0);
    assert(std::strcmp(mora::ui::darkGlass, "#101116B8") == 0);
    assert(std::strcmp(mora::ui::darkGlassBorder, "#FFFFFF1F") == 0);
    assert(std::strcmp(mora::ui::activeGlass, "#FFD60024") == 0);
    assert(std::strcmp(mora::ui::lightGlass, "#FFFFFFD1") == 0);
    assert(mora::ui::backdropBlurPx == 18);
    const auto lightByEnum = mora::ui::palette(mora::ui::Theme::Light);
    const auto darkByEnum = mora::ui::palette(mora::ui::Theme::Dark);
    assert(light.page != nullptr && dark.page != nullptr && amber.page != nullptr);
    assert(light.accent != nullptr && dark.accent != nullptr && amber.accent != nullptr);
    assert(std::strcmp(light.page, "#F2F6FA") == 0);
    assert(std::strcmp(dark.page, "#0B1018") == 0);
    assert(std::strcmp(amber.accent, "#C9A15A") == 0);
    assert(std::strcmp(lightByEnum.accent, "#2C6BA5") == 0);
    assert(std::strcmp(darkByEnum.accent, "#A78BFA") == 0);
    assert(std::strcmp(amber.signal, "#BD4250") == 0);
    assert(std::strcmp(dark.focus, "#6CD9C2") == 0);
    assert(std::strcmp(amber.onAccent, "#15110A") == 0);
    return 0;
}
