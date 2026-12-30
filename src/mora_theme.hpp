#pragma once

#include <cstddef>

namespace mora::ui {

enum class Theme {
    Amber, // Legacy alias for MORA Dark.
    Light,
    Dark,
    Imperial,
    Veles,
    LobsterNoir,
    Mosscore,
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
inline constexpr int feedbackMotionMinMs = 80;
inline constexpr int feedbackMotionMaxMs = 140;
inline constexpr int panelMotionMaxMs = 240;
inline constexpr int contextMotionMaxMs = 380;
inline constexpr int ecoMotionMaxMs = 80;

inline constexpr int spacingAt(std::size_t index) noexcept {
    constexpr int scale[] = {4, 8, 12, 16, 24, 32, 48};
    return scale[index < (sizeof(scale) / sizeof(scale[0]))
        ? index : (sizeof(scale) / sizeof(scale[0])) - 1];
}

inline constexpr Palette palette(Theme theme) noexcept {
    if (theme == Theme::Mosscore) {
        // Optional organic-future profile from the MOSSCORE Figma prototypes.
        return {
            "#F3F4EC", "#FBFCF8", "#20251F", "#4E584C", "#6C756D",
            "#D8DED1", "#8F9B63", "#A8B18A", "#171B14",
            "#698E83", "#101A17", "#E3E9D9", "#536044",
            "#6F8D77", "#101A17"
        };
    }
    if (theme == Theme::LobsterNoir) {
        // VentuSample's Crate / Chop / Print identity: press burgundy,
        // sleeve cream, tape amber, cut pink and meter teal.
        return {
            "#260D22", "#32172D", "#F6E4C7", "#F6E4C7", "#D2BFA9",
            "#6B4055", "#FFB35C", "#F6E4C7", "#260D22",
            "#38C7BA", "#260D22", "#4A1E3B", "#F6E4C7",
            "#F05C8D", "#260D22"
        };
    }
    if (theme == Theme::Light) {
        return {
            "#F7F0E5", "#FFFBF4", "#20170F", "#574333", "#806C58",
            "#DCCCB8", "#BC6E31", "#D98A45", "#20170F",
            "#B7A06F", "#20170F", "#F1DFC2", "#603716",
            "#DCC7A9", "#20170F"
        };
    }
    // MORA Dark and the source-compatible Amber mode share the same
    // neutral material foundation. VentuSample retains its violet identity.
    return {
        "#100C08", "#21180F", "#FFF0D6", "#D7C2A0", "#A48C6E",
        "#59422B", "#F2A848", "#FFCA75", "#1B120A",
        "#8FC7B2", "#102019", "#3B2816", "#FFD38A",
        "#4D2A18", "#FFF0D6"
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
