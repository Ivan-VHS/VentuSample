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
    const auto light = mora::ui::palette(mora::ui::Theme::Light);
    const auto dark = mora::ui::palette(mora::ui::Theme::Dark);
    const auto amber = mora::ui::palette(mora::ui::Theme::Amber);
    const auto darkCompatibility = mora::ui::palette(true);
    const auto lightCompatibility = mora::ui::palette(false);

    assert(std::strcmp(dark.page, "#050505") == 0);
    assert(std::strcmp(dark.surface, "#111315") == 0);
    assert(std::strcmp(dark.accent, "#FFD700") == 0);
    assert(std::strcmp(light.page, "#F4F1E8") == 0);
    assert(std::strcmp(light.accent, "#805400") == 0);
    assert(std::strcmp(amber.accent, dark.accent) == 0);
    assert(std::strcmp(darkCompatibility.accent, dark.accent) == 0);
    assert(std::strcmp(lightCompatibility.accent, light.accent) == 0);
    assert(dark.secondaryAccent != nullptr && light.onSecondaryAccent != nullptr);
    return 0;
}
