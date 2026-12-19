#pragma once

namespace mora::ui {

enum class Theme {
    CrateGraph,
    Amber,
    Light,
    Dark,
    Imperial,
};

// New installations use the tactile CrateGraph workstation profile.
inline constexpr Theme defaultTheme = Theme::CrateGraph;
inline constexpr char defaultThemeId[] = "crategraph";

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
    case Theme::CrateGraph:
        return {
            "#0A0809", "#200C0C", "#F7EDEA", "#E8C4C1", "#C9ADAB",
            "#443D3E", "#E95D5B", "#FF8078", "#0A0809",
            "#E95D5B", "#0A0809", "#560E11", "#FFC4BE",
            "#560E11", "#F7EDEA"
        };
    case Theme::Light:
        return {
            "#F2F6FA", "#FFFFFF", "#17212B", "#43515E", "#687582",
            "#D7DEE5", "#2C6BA5", "#407DB4", "#FFFFFF",
            "#D97757", "#FFFFFF", "#DCEAF6", "#1F5D8E",
            "#245B8A", "#FFFFFF"
        };
    case Theme::Dark:
        return {
            "#0B1018", "#151E2A", "#F4F7FA", "#D7DEE8", "#AAB4C0",
            "#344254", "#A78BFA", "#BEA8FF", "#171126",
            "#6CD9C2", "#0B1018", "#2B2441", "#6CD9C2",
            "#6B59A4", "#F4F7FA"
        };
    case Theme::Imperial:
        return {
            "#050505", "#101010", "#F5F5F5", "#E5E5E5", "#A8A8A8",
            "#3A3A3A", "#FFD700", "#FFEA5C", "#070707",
            "#FFC400", "#070707", "#2E2E2E", "#F7FF00",
            "#CCA000", "#070707"
        };
    case Theme::Amber:
    default:
        return {
            "#050505", "#141414", "#FFFFFF", "#F5EED6", "#D4D4D4",
            "#4A4A4A", "#C9A15A", "#DAB877", "#15110A",
            "#BD4250", "#FFFFFF", "#2E2E2E", "#F7FF00",
            "#B58E4C", "#15110A"
        };
    }
}

/* Preserve the previously shipped bool API used by existing tests/callers. */
inline Palette palette(bool dark) noexcept {
    return palette(dark ? Theme::Dark : Theme::Light);
}

} // namespace mora::ui
