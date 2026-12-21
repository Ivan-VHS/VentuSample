#pragma once

namespace mora::ui {

enum class Theme {
    Amber,  // Compatibility name: resolves to the dark Technical Atlas palette.
    Light,
    Dark,
    Imperial,
    LobsterNoir,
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
    if (theme == Theme::Dark || theme == Theme::Amber) {
        return {
            "#081B29", "#102B3D", "#EDF4F7", "#C6D5DE", "#A1B6C1",
            "#3F6172", "#7EB9D1", "#9ACBE0", "#08202C",
            "#FF938E", "#241012", "#254A5E", "#F0C27B",
            "#F0C27B", "#1D1A11"
        };
    }
    return {
        "#F1F5F7", "#FFFFFF", "#122D3C", "#365666", "#526F7D",
        "#BFCDD3", "#286783", "#1F536A", "#FFFFFF",
        "#A23737", "#FFFFFF", "#D8E7ED", "#875B24",
        "#875B24", "#FFFFFF"
    };
}

/* Preserve the existing boolean API while fixing the duplicate overload. */
inline Palette palette(bool dark) noexcept {
    return palette(dark ? Theme::Dark : Theme::Light);
}

} // namespace mora::ui
