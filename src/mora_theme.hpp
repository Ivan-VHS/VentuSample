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

inline constexpr int nativeBackdropAttribute = 38;
inline constexpr int nativeBackdropMainWindow = 2;
inline constexpr int spacingBasePx = 4;
inline constexpr int minimumTargetPx = 44;
inline constexpr int focusRingWidthPx = 2;
inline constexpr int feedbackMotionMinMs = 80;
inline constexpr int feedbackMotionMaxMs = 140;
inline constexpr int panelMotionMaxMs = 240;
inline constexpr int contextMotionMaxMs = 380;
inline constexpr int ecoMotionMaxMs = 80;

constexpr int spacingAt(int index) noexcept {
    constexpr int values[] = {4, 8, 12, 16, 24, 32, 48};
    if (index < 0) return spacingBasePx;
    if (index >= 7) return values[6];
    return values[index];
}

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

constexpr Palette palette(Theme theme) noexcept {
    if (theme == Theme::Light) {
        return {
            "#F4F1E8", "#FFFDF8", "#211C17", "#51483F", "#756B60",
            "#D5CABB", "#805400", "#966B24", "#FFFFFF",
            "#B42332", "#FFFFFF", "#F2E6D1", "#805400",
            "#EAE4D8", "#211C17"
        };
    }

    // Amber remains a source-compatible identifier for the MORA Dark profile.
    return {
        "#050505", "#111315", "#F5F5F5", "#D8DADF", "#979BA4",
        "#34373D", "#FFD700", "#FFE36A", "#070707",
        "#EF4444", "#FFFFFF", "#332A00", "#FFE36A",
        "#1A1C20", "#F5F5F5"
    };
}

constexpr Palette palette(bool dark) noexcept {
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
