#pragma once

namespace mora::ui {

enum class Theme {
    Amber,
    Light,
    Dark,
    Imperial,
};

// New installations use the calibrated Cyber Gold / Imperial Noir profile.
// The nine-color brand scale is independent from semantic success/error colors.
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

struct BrandScale {
    const char* black1;
    const char* black2;
    const char* black3;
    const char* yellow1;
    const char* yellow2;
    const char* yellow3;
    const char* white1;
    const char* white2;
    const char* white3;
};

inline constexpr BrandScale brandScale{
    "#050507", "#101116", "#1E2028",
    "#FFD600", "#FFF07A", "#B88600",
    "#FFFFFF", "#F2F3F5", "#A1A6B3"
};

inline constexpr const char darkGlass[] = "#101116B8";
inline constexpr const char darkGlassBorder[] = "#FFFFFF1F";
inline constexpr const char darkGlassTopHighlight[] = "#FFFFFF29";
inline constexpr const char activeGlass[] = "#FFD60024";
inline constexpr const char activeGlassBorder[] = "#FFD60073";
inline constexpr const char lightGlass[] = "#FFFFFFD1";
inline constexpr const char lightGlassBorder[] = "#0505071F";
inline constexpr int backdropBlurPx = 18;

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
    case Theme::Imperial:
        return {
            "#050507", "#101116", "#FFFFFF", "#F2F3F5", "#A1A6B3",
            "#1E2028", "#FFD600", "#FFF07A", "#050507",
            "#FF7777", "#FFFFFF", "#B88600", "#FFD600",
            "#B88600", "#050507"
        };
    case Theme::Amber:
    default:
        return {
            "#211913", "#33261D", "#FFF3E2", "#E7D2B8", "#C4A98A",
            "#75543A", "#D58B3D", "#EAA653", "#211913",
            "#B64A40", "#FFFFFF", "#60442E", "#F3C16B",
            "#526347", "#FFF3E2"
        };
    }
}

/* Preserve the previously shipped bool API used by existing tests/callers. */
inline Palette palette(bool dark) noexcept {
    return palette(dark ? Theme::Dark : Theme::Light);
}

} // namespace mora::ui
