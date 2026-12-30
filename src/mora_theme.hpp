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
    Studio,
};

// New installations use the shared MORA black / chalk / signal-yellow profile.
// Product-local palettes remain selectable for users who need them.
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
    if (theme == Theme::Studio) {
        // VentuSample Studio: deep graphite, arctic cyan and a restrained
        // champagne transport signal. Status green remains semantically distinct.
        return {
            "#F3F2EA", "#FFFFFF", "#171A16", "#374035", "#596254",
            "#C9D0C2", "#879354", "#A6B06D", "#11140F",
            "#698E83", "#101A17", "#E3E9D9", "#536044",
            "#6F8D77", "#FFFFFF"
        };
    }
    if (theme == Theme::LobsterNoir) {
        // Kept as a compatibility theme ID; the product uses Mora surfaces.
        return {
            "#151114", "#241B22", "#FFF7EE", "#E8DCD2", "#CBBDB3",
            "#66515E", "#D7A65D", "#E8BE7B", "#151114",
            "#779C95", "#101A18", "#44303D", "#E3B978",
            "#A96D82", "#1D1218"
        };
    }
    if (theme == Theme::Light) {
        return {
            "#F5F3ED", "#FFFFFF", "#080808", "#292929", "#505050",
            "#B9B6AC", "#D1A900", "#E7C34F", "#080808",
            "#D6B85D", "#080808", "#F4E28A", "#080808",
            "#E4E3DE", "#080808"
        };
    }
    // MORA Dark and the source-compatible Amber mode share the unified
    // graphite surface with white typography and signal-yellow actions.
    return {
        "#080808", "#171717", "#FFFFFF", "#EEEEEE", "#C7C7C7",
        "#505050", "#FFD600", "#FFE66E", "#080808",
        "#F0CB65", "#080808", "#574800", "#FFD600",
        "#2E2E2E", "#FFFFFF"
    };
}

inline constexpr Palette palette(bool dark) noexcept {
    return palette(dark ? Theme::Dark : Theme::Light);
}

} // namespace mora::ui
