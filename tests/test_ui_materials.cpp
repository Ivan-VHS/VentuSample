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
    const auto imperial = mora::ui::palette(mora::ui::Theme::Imperial);
    assert(std::strcmp(mora::ui::defaultThemeId, "crategraph") == 0);
    assert(std::strcmp(defaultPalette.page, "#0A0809") == 0);
    assert(std::strcmp(defaultPalette.surface, "#200C0C") == 0);
    assert(std::strcmp(defaultPalette.ink, "#F7EDEA") == 0);
    assert(std::strcmp(defaultPalette.accent, "#E95D5B") == 0);
    assert(std::strcmp(defaultPalette.onAccent, "#0A0809") == 0);
    assert(std::strcmp(defaultPalette.selection, "#560E11") == 0);
    assert(std::strcmp(defaultPalette.border, "#443D3E") == 0);
    assert(std::strcmp(imperial.page, "#050505") == 0);
    assert(std::strcmp(imperial.surface, "#141414") == 0);
    assert(std::strcmp(imperial.accent, "#FFE600") == 0);
    const auto lightByEnum = mora::ui::palette(mora::ui::Theme::Light);
    const auto darkByEnum = mora::ui::palette(mora::ui::Theme::Dark);
    assert(light.page != nullptr && dark.page != nullptr && amber.page != nullptr);
    assert(light.accent != nullptr && dark.accent != nullptr && amber.accent != nullptr);
    assert(std::strcmp(light.page, "#FCFBF7") == 0);
    assert(std::strcmp(dark.page, "#050505") == 0);
    assert(std::strcmp(amber.accent, "#FFE600") == 0);
    assert(std::strcmp(lightByEnum.accent, "#FFE600") == 0);
    assert(std::strcmp(darkByEnum.accent, "#FFE600") == 0);
    assert(std::strcmp(amber.signal, "#FFC400") == 0);
    assert(std::strcmp(dark.focus, "#F7FF00") == 0);
    assert(std::strcmp(amber.onAccent, "#0A0A0A") == 0);
    return 0;
}
