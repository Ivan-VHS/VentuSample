#pragma once

namespace mora::ui {

enum class Theme {
    Amber,
    Light,
    Dark,
};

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
    case Theme::Light:
        return {
            "#F2F6FA", "#FFFFFF", "#172B3E", "#3D5368", "#687D91",
            "#C7D5E1", "#2C6BA5", "#4789C2", "#FFFFFF",
            "#B83F54", "#FFFFFF", "#D9E9F7", "#087B9B",
            "#B84E83", "#FFFFFF"
        };
    case Theme::Dark:
        return {
            "#0B1018", "#141D29", "#F3F6FA", "#CED7E2", "#91A0B0",
            "#354454", "#A78BFA", "#C1AEFF", "#1D1730",
            "#FF8EAC", "#330A1A", "#242039", "#6CD9C2",
            "#65C8BE", "#0C2528"
        };
    case Theme::Amber:
    default:
        return {
            "#090D12", "#151E28", "#F3F5F7", "#CAD4DF", "#94A3B2",
            "#3A4A5B", "#C9A15A", "#E0BD7B", "#15110A",
            "#BD4250", "#FFFFFF", "#2D3A4B", "#8FC7D9",
            "#8FC7D9", "#0D1820"
        };
    }
}

/* Preserve the previously shipped bool API used by existing tests/callers. */
inline Palette palette(bool dark) noexcept {
    return palette(dark ? Theme::Dark : Theme::Light);
}

} // namespace mora::ui
