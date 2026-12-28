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
};

inline constexpr Theme defaultTheme = Theme::Dark;
inline constexpr char defaultThemeId[] = "dark";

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
inline constexpr int spacingBasePx = 8;
inline constexpr int minimumTargetPx = 44;
inline constexpr int focusRingWidthPx = 2;
inline constexpr int feedbackMotionMinMs = 90;
inline constexpr int feedbackMotionMaxMs = 140;
inline constexpr int panelMotionMaxMs = 240;
inline constexpr int contextMotionMaxMs = 260;
inline constexpr int ecoMotionMaxMs = 80;

inline constexpr int spacingAt(std::size_t index) noexcept {
    constexpr int scale[] = {8, 16, 24, 32, 48, 64, 80};
    return scale[index < (sizeof(scale) / sizeof(scale[0]))
        ? index : (sizeof(scale) / sizeof(scale[0])) - 1];
}

inline constexpr Palette palette(Theme theme) noexcept {
    if (theme == Theme::Mosscore) {
        // Quiet organic variant: muted olive, chalk and mineral sage.
        return {
            "#F3F4EC", "#FBFCF8", "#20251F", "#4E584C", "#6C756D",
            "#D8DED1", "#8F9B63", "#A8B18A", "#171B14",
            "#698E83", "#101A17", "#E3E9D9", "#536044",
            "#6F8D77", "#FFFFFF"
        };
    }
    if (theme == Theme::LobsterNoir) {
        // Press-burgundy variant with restrained amber and muted mineral teal.
        return {
            "#1D1218", "#2B1B25", "#F4E8DC", "#E0CFC0", "#BFAE9F",
            "#59404E", "#D3A15E", "#E3B978", "#1D1218",
            "#779C95", "#101A18", "#44303D", "#E3B978",
            "#A96D82", "#1D1218"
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
    // Dark, Amber, Imperial and Veles use the single MORA Noir base palette.
    return {
        "#0A0A0A", "#1A1A1A", "#FFFFFF", "#D0D0D0", "#8A8A8A",
        "#3A3A3A", "#D4AF37", "#E5C65B", "#0A0A0A",
        "#16A34A", "#FFFFFF", "#493A16", "#D4AF37",
        "#6B46C1", "#FFFFFF"
    };
}

inline constexpr Palette palette(bool dark) noexcept {
    return palette(dark ? Theme::Dark : Theme::Light);
}

} // namespace mora::ui
