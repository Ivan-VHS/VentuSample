#pragma once

namespace mora::ui {

enum class Theme {
    Light,
    Dark,
    Amber = Dark, // legacy alias only; MORA exposes exactly two appearance modes
};

// VentuSample's product-owned Lobster Noir profile is the default workstation theme.
inline constexpr Theme defaultTheme = Theme::LobsterNoir;
inline constexpr char defaultThemeId[] = "lobster";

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
    if (theme == Theme::Light) {
        return {
            "#F2F6FA", "#FFFFFF", "#172B3E", "#3D5368", "#596D82",
            "#D6D0E7", "#5B43B5", "#49359D", "#FFFFFF",
            "#B83F54", "#FFFFFF", "#E6E0F7", "#087B9B",
            "#B84E83", "#FFFFFF"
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

} // namespace mora::ui
