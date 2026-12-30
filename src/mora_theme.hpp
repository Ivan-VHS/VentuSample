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
inline constexpr int spacingBasePx = 8;
inline constexpr int minimumTargetPx = 44;
inline constexpr int focusRingWidthPx = 2;
inline constexpr int feedbackMotionMinMs = 90;
inline constexpr int feedbackMotionMaxMs = 140;
inline constexpr int panelMotionMaxMs = 240;
inline constexpr int contextMotionMaxMs = 260;
inline constexpr int ecoMotionMaxMs = 80;

inline constexpr int spacingAt(std::size_t index) noexcept {
    constexpr int scale[] = {8, 16, 24, 32, 48, 64, 80};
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
            "#F7F5FC", "#FFFFFF", "#211C2F", "#4C435F", "#6C647C",
            "#D8D1E8", "#7058BB", "#5A45A2", "#FFFFFF",
            "#80570E", "#FFFFFF", "#E9E3FA", "#7058BB",
            "#258E88", "#FFFFFF"
        };
    }
    // Dark, Amber, Imperial and Veles share the Sonic Violet product identity.
    return {
        "#0A0A0A", "#1A1A1A", "#FFFFFF", "#D0D0D0", "#8A8A8A",
        "#3A3A3A", "#ECA75C", "#F7C58E", "#0A0A0A",
        "#72D5A6", "#FFFFFF", "#49301D", "#ECA75C",
        "#A895FF", "#FFFFFF"
    };
}

inline constexpr Palette palette(bool dark) noexcept {
    return palette(dark ? Theme::Dark : Theme::Light);
}


namespace sovereign_depth {
inline constexpr const char page[] = "#090C12";
inline constexpr const char surface[] = "#141B25";
inline constexpr const char surfaceRaised[] = "#202A38";
inline constexpr const char surfaceFloating[] = "#2B394A";
inline constexpr const char edge[] = "#3A4B60";
inline constexpr const char highlight[] = "rgba(255,255,255,0.08)";
inline constexpr const char ambientShadow[] = "#03060B";
inline constexpr const char accentPrimary[] = "#ECA75C";
inline constexpr const char accentSecondary[] = "#A895FF";
inline constexpr const char signalSuccess[] = "#72D5A6";
inline constexpr int panelRadiusPx = 16;
inline constexpr int cardRadiusPx = 13;
inline constexpr int controlRadiusPx = 10;
inline constexpr int elevationFastMs = 140;
inline constexpr int elevationPanelMs = 220;
} // namespace sovereign_depth

} // namespace mora::ui
