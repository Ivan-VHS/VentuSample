#pragma once

#include <cstddef>

namespace mora::ui {

enum class Theme {
    Light,
    Dark,
    Imperial,
    Veles,
};

// New installations use the high-contrast, light-first IVHS Triad 22 profile.
// Dark/Imperial remains available as an explicit user preference.
inline constexpr Theme defaultTheme = Theme::Light;
inline constexpr char defaultThemeId[] = "light";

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
inline constexpr int shellNavigationMinimumPx = 188;
inline constexpr int shellNavigationPreferredPx = 224;
inline constexpr int shellInspectorMinimumPx = 220;
inline constexpr int shellInspectorPreferredPx = 256;
inline constexpr int shellWorkspaceMinimumPx = 520;
inline constexpr int shellFullLayoutBreakpointPx =
    shellNavigationPreferredPx + shellInspectorPreferredPx + shellWorkspaceMinimumPx;
inline constexpr int feedbackMotionMinMs = 80;
inline constexpr int feedbackMotionMaxMs = 140;
inline constexpr int panelMotionMaxMs = 240;
inline constexpr int contextMotionMaxMs = 380;
inline constexpr int ecoMotionMaxMs = 80;

inline constexpr int spacingAt(int index) noexcept {
    constexpr int scale[] = {4, 8, 12, 16, 24, 32, 48};
    return scale[index < 0 ? 0 : (index > 6 ? 6 : index)];
}

inline Palette palette(Theme theme) noexcept {
    switch (theme) {
    case Theme::Veles:
        return {
            "#17100B", "#281A12", "#F1E0C1", "#D2B78C", "#B8A17D",
            "#705037", "#B17A38", "#D39A52", "#140E09", "#D7B66A",
            "#17100B", "#47301E", "#F2CF78", "#5F7440", "#F2E4C7"
        };
    case Theme::Light:
        return {
            "#F1EAE0", "#FBF7F0", "#201913", "#4B3B2D", "#625140",
            "#CCBDAA", "#80502C", "#704323", "#FFFFFF",
            "#923D34", "#FFFFFF", "#E8D5B8", "#70471F",
            "#305D72", "#FFFFFF"
        };
    case Theme::Dark:
        return {
            "#0B1018", "#141D29", "#F3F6FA", "#CED7E2", "#91A0B0",
            "#354454", "#A78BFA", "#C1AEFF", "#1D1730",
            "#FF8EAC", "#330A1A", "#242039", "#6CD9C2",
            "#65C8BE", "#0C2528"
        };
    case Theme::Imperial:
    case Theme::Amber:
    default:
        return {
            "#0C0B09", "#181511", "#F3EDE4", "#D8C9B6", "#B3A18D",
            "#5A4937", "#E8BE76", "#F1D39A", "#21180F",
            "#E8897D", "#210F0D", "#403326", "#E8BE76",
            "#78B5AC", "#10211E"
        };
    }
    return {
        "#0B1018", "#141D29", "#F3F6FA", "#CED7E2", "#91A0B0",
        "#354454", "#A78BFA", "#C1AEFF", "#1D1730",
        "#FF8EAC", "#330A1A", "#242039", "#6CD9C2",
        "#65C8BE", "#0C2528"
    };
}

/* Preserve the existing boolean API while fixing the duplicate overload. */
inline Palette palette(bool dark) noexcept {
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
