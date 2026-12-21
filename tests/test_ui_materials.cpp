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
    const auto light = mora::ui::palette(false);
    const auto dark = mora::ui::palette(true);
    static_assert(mora::ui::spacingBasePx == 4);
    static_assert(mora::ui::minimumTargetPx == 44);
    static_assert(mora::ui::focusRingWidthPx == 2);
    static_assert(mora::ui::shellNavigationMinimumPx == 188);
    static_assert(mora::ui::shellNavigationPreferredPx == 224);
    static_assert(mora::ui::shellInspectorMinimumPx == 220);
    static_assert(mora::ui::shellInspectorPreferredPx == 256);
    static_assert(mora::ui::shellWorkspaceMinimumPx == 520);
    static_assert(mora::ui::shellFullLayoutBreakpointPx == 1000);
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
