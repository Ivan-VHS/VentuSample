#pragma once

namespace mora::ui {

enum class Theme {
    Amber,
    Light,
    Dark,
    Imperial,
};

// The default profile translates the reference photographs into a quiet studio:
// warm paper text, dark timber surfaces, brushed-brass actions and separate signal hues.
inline constexpr Theme defaultTheme = Theme::Imperial;
inline constexpr char defaultThemeId[] = "imperial";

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
            "#F1EAE0", "#FBF7F0", "#201913", "#4B3B2D", "#625140",
            "#CCBDAA", "#80502C", "#704323", "#FFFFFF",
            "#923D34", "#FFFFFF", "#E8D5B8", "#70471F",
            "#305D72", "#FFFFFF"
        };
    case Theme::Dark:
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
}

/* Preserve the previously shipped bool API used by existing tests/callers. */
inline Palette palette(bool dark) noexcept {
    return palette(dark ? Theme::Dark : Theme::Light);
}

} // namespace mora::ui
