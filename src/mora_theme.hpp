#pragma once

namespace mora::ui {

enum class Theme {
    Amber,
    Light,
    Dark,
    Imperial,
    Triad1, Triad2, Triad3, Triad4, Triad5, Triad6, Triad7, Triad8, Triad9,
};

// New installations use the audio-derived Imperial Noir profile.
// C/G tonic maps to the neutral work surface; the fifth is the action signal.
inline constexpr Theme defaultTheme = Theme::Triad1;
inline constexpr char defaultThemeId[] = "triad-1-volcanic-amber";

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
    case Theme::Imperial:
        return {
            "#050505", "#101010", "#F5F5F5", "#D8DADF", "#979BA4",
            "#34373D", "#FFD700", "#FFE36A", "#070707",
            "#FF7777", "#070707", "#332A00", "#FFD700",
            "#79B8FF", "#070707"
        };

    case Theme::Triad1:
        return {"#0A0B0E","#212225","#FFFFFF","#E2E2E2","#B6B6B7","#2F3033",
            "#FFB800","#EBA900","#000000","#FF7B7B","#000000","#47360A","#FFB800",
            "#79B8FF","#000000"};
    case Theme::Triad2:
        return {"#0D1B2A","#222F3E","#FFFFFF","#E2E4E5","#B6BBBF","#2F3B49",
            "#FF6B35","#FF7745","#000000","#FF7B7B","#000000","#4A2F2D","#FF6B35",
            "#79B8FF","#000000"};
    case Theme::Triad3:
        return {"#11221B","#283730","#FFFFFF","#E2E4E4","#B8BDBB","#36443D",
            "#F2A900","#F3B014","#000000","#FF7B7B","#000000","#494414","#F2A900",
            "#79B8FF","#000000"};
    case Theme::Triad4:
        return {"#F8FAFC","#E1E3E7","#000000","#1E1E1E","#4A4B4C","#D3D6DA",
            "#0066FF","#1472FF","#FFFFFF","#A52A2A","#FFFFFF","#BAD5FD","#0066FF",
            "#1658A5","#FFFFFF"};
    case Theme::Triad5:
        return {"#FAF6F0","#E5E1DB","#000000","#1E1E1D","#4B4A48","#D8D4CF",
            "#D94E34","#DC5C44","#000000","#A52A2A","#FFFFFF","#F2CCC1","#D94E34",
            "#1658A5","#FFFFFF"};
    case Theme::Triad6:
        return {"#EEF4F2","#D8DFDE","#000000","#1D1D1D","#474949","#CBD3D3",
            "#FF4F5E","#FF5D6B","#000000","#A52A2A","#FFFFFF","#F2CBCD","#CC3F4B",
            "#1658A5","#FFFFFF"};
    case Theme::Triad7:
        return {"#06121E","#1C2933","#FFFFFF","#E1E3E4","#B4B8BC","#2A3640",
            "#00E5A8","#00D39B","#000000","#FF7B7B","#000000","#044740","#00E5A8",
            "#79B8FF","#000000"};
    case Theme::Triad8:
        return {"#1B1026","#31273A","#FFFFFF","#E4E2E5","#BBB7BE","#3F3547",
            "#F5B700","#E1A800","#000000","#FF7B7B","#000000","#523A1C","#F5B700",
            "#79B8FF","#000000"};
    case Theme::Triad9:
        return {"#0C0F0D","#232624","#FFFFFF","#E2E2E2","#B6B7B6","#313432",
            "#A3E635","#96D431","#000000","#FF7B7B","#000000","#324517","#A3E635",
            "#79B8FF","#000000"};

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
