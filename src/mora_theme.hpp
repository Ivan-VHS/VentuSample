#pragma once

#include <cstddef>

namespace mora::ui {

enum class Theme {
    Light,
    Dark,
    Imperial,
    Veles,
};

// New installations use the audio-derived Imperial Noir profile.
// C/G tonic maps to the neutral work surface; the fifth is the action signal.
inline constexpr Theme defaultTheme = Theme::Veles;
inline constexpr char defaultThemeId[] = "veles";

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
            "#F2F6FA", "#FFFFFF", "#172B3E", "#3D5368", "#596D82",
            "#D6D0E7", "#5B43B5", "#49359D", "#FFFFFF",
            "#B83F54", "#FFFFFF", "#E6E0F7", "#087B9B",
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
