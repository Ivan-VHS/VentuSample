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

inline Palette palette(bool dark) noexcept {
    if (dark) {
        return {
            "#050505", "#101010", "#FFFFFF", "#E5E5E5", "#A6A6A6",
            "#3A3A3A", "#A78BFA", "#C1AEFF", "#1D1730",
            "#FF8EAC", "#330A1A", "#242039", "#6CD9C2"
        };
    }
    return {
        "#050505", "#101010", "#FFFFFF", "#D8D8D8", "#A3A3A3",
        "#343434", "#FFD700", "#FFE36E", "#070707",
        "#FF7777", "#070707", "#3B3000", "#FFD700"
    };
}

inline Palette palette(bool dark) noexcept {
    return palette(dark ? Theme::Dark : Theme::Light);
}

} // namespace mora::ui
