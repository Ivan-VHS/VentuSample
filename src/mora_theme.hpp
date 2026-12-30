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
    if (theme == Theme::LobsterNoir) {
        // Kept as a compatibility theme ID; the product uses Mora surfaces.
        return {
            "#050505", "#141414", "#F7F7F5", "#E0E0E0", "#A8A8A8",
            "#363636", "#FFE600", "#FFF29A", "#090909",
            "#FFE600", "#090909", "#49420F", "#FFE600",
            "#D8D8D8", "#090909"
        };
    }
    if (theme == Theme::Light) {
        return {
            "#F4F4F1", "#FFFFFF", "#111111", "#353535", "#666666",
            "#D8D8D2", "#B18F00", "#8C7200", "#090909",
            "#B43D37", "#FFFFFF", "#FFF3A6", "#6A6A6A",
            "#303030", "#FFFFFF"
        };
    }
    // MORA Dark and the source-compatible Amber mode share the unified
    // graphite surface with white typography and signal-yellow actions.
    return {
        "#050505", "#101010", "#F7F7F5", "#D7D7D2", "#A2A29C",
        "#343434", "#FFE600", "#FFF29A", "#090909",
        "#FFE600", "#090909", "#49420F", "#FFE600",
        "#D8D8D8", "#090909"
    };
}

inline constexpr Palette palette(bool dark) noexcept {
    return palette(dark ? Theme::Dark : Theme::Light);
}

} // namespace mora::ui
