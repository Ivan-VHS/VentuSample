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
            "#F3F4E9", "#FCFDF7", "#142C25", "#315144", "#718078",
            "#D9E9C9", "#D5F277", "#E4F6AD", "#142C25",
            "#D5F277", "#142C25", "#E8F0D9", "#315144",
            "#4E8060", "#FFFFFF"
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
            "#EDE7DC", "#F8F4EC", "#272018", "#51463B", "#706255",
            "#D5C7B4", "#775DAA", "#60488F", "#FFFFFF",
            "#AA4541", "#FFFFFF", "#EBDCC5", "#3E756B",
            "#3E756B", "#FFFFFF"
        };
    }
    // MORA Dark and the source-compatible Amber mode share the same
    // neutral material foundation. VentuSample retains its violet identity.
    return {
        "#0B0C0E", "#181B20", "#F5F1E8", "#D7D0C5", "#B4AA9B",
        "#45454A", "#B59AE8", "#C9B6F0", "#21182D",
        "#E17470", "#270D0A", "#342A41", "#86B7AA",
        "#86B7AA", "#0D1B16"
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
