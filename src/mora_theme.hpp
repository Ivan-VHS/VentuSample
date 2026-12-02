#pragma once

#include <array>
#include <cstddef>

namespace mora::ui {

/* Cross-project geometry contract, in logical Qt pixels. */
inline constexpr int spacingBasePx = 4;
inline constexpr std::array<int, 7> spacingScalePx{4, 8, 12, 16, 24, 32, 48};
inline constexpr int minimumTargetPx = 44;
inline constexpr int focusRingWidthPx = 2;
inline constexpr int feedbackMotionMinMs = 80;
inline constexpr int feedbackMotionMaxMs = 140;
inline constexpr int panelMotionMaxMs = 240;
inline constexpr int contextMotionMaxMs = 380;
inline constexpr int ecoMotionMaxMs = 80;

constexpr int spacingAt(std::size_t index) noexcept {
    return index < spacingScalePx.size()
        ? spacingScalePx[index]
        : spacingScalePx.back();
}

inline constexpr unsigned long nativeBackdropAttribute = 38;
inline constexpr unsigned long nativeBackdropMainWindow = 2;

struct Palette {
    const char* page;
    const char* surface;
    const char* ink;
    const char* secondary;
    const char* muted;
    const char* border;
    const char* accent;
    const char* accentHover;
    const char* onAccent;
    const char* signal;
    const char* onSignal;
    const char* selection;
    const char* focus;
};

inline Palette palette(bool dark) noexcept {
    if (dark) {
        return {
            "#050505", "#101010", "#FFFFFF", "#E5E5E5", "#A6A6A6",
            "#3A3A3A", "#FFD700", "#FFE6A3", "#070707",
            "#FF7777", "#070707", "#2B2200", "#FFE6A3"
        };
    }
    return {
        "#F7F1E6", "#FFFDF8", "#2B2118", "#514334", "#6D5E4E",
        "#D6C6AE", "#805400", "#966B24", "#FFFFFF",
        "#A63D36", "#FFFFFF", "#F2E6D1", "#805400"
    };
}

} // namespace mora::ui
