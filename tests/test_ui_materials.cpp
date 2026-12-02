#include "mora_theme.hpp"

#include <cassert>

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

    assert(light.page != nullptr && dark.page != nullptr);
    assert(light.accent != nullptr && dark.accent != nullptr);
    return 0;
}
