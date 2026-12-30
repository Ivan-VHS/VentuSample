#pragma once

#include <cstddef>

namespace mora::ui {

enum class Theme {
    Amber, // Legacy alias for MORA Dark.
    Light,
    Dark,
    Imperial, // Legacy alias for MORA Dark.
    Veles, // Legacy alias for MORA Dark.
    LobsterNoir,
    Mosscore,
};

// New installations use the Mora noir workspace. Light mode remains selectable.
inline constexpr Theme defaultTheme = Theme::Dark;
inline constexpr char defaultThemeId[] = "dark";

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
    const char* secondaryAccent;
    const char* onSecondaryAccent;
};

inline constexpr int nativeBackdropAttribute = 38;
inline constexpr int nativeBackdropMainWindow = 2;
inline constexpr int spacingBasePx = 4;
inline constexpr int minimumTargetPx = 44;
inline constexpr int focusRingWidthPx = 2;
inline constexpr int feedbackMotionMinMs = 90;
inline constexpr int feedbackMotionMaxMs = 140;
inline constexpr int panelMotionMaxMs = 240;
inline constexpr int contextMotionMaxMs = 260;
inline constexpr int ecoMotionMaxMs = 80;

inline constexpr int spacingAt(std::size_t index) noexcept {
    constexpr int scale[] = {4, 8, 12, 16, 24, 32, 48};
    return scale[index < (sizeof(scale) / sizeof(scale[0]))
        ? index : (sizeof(scale) / sizeof(scale[0])) - 1];
}

inline constexpr Palette palette(Theme theme) noexcept {
    if (theme == Theme::Mosscore) {
        // Quiet organic variant: muted olive, chalk and mineral sage.
        return {
            "#FFFFFF", "#F5F5F5", "#080808", "#303030", "#666666",
            "#D0D0D0", "#FFD700", "#B18F00", "#080808",
            "#AA4541", "#FFFFFF", "#FFF1A3", "#8C7200",
            "#E5E5E5", "#080808"
        };
    }
    // Mora Dark, Amber, Imperial and Veles share one neutral workspace palette.
    // The signal channel remains red for clipping and critical audio states.
    return {
        "#080808", "#141414", "#FFFFFF", "#E5E5E5", "#A6A6A6",
        "#3A3A3A", "#FFD700", "#FFE45C", "#080808",
        "#FF7777", "#080808", "#2B2200", "#FFD700",
        "#E5E5E5", "#080808"
    };
}

inline constexpr Palette palette(bool dark) noexcept {
    return palette(dark ? Theme::Dark : Theme::Light);
}

} // namespace mora::ui
