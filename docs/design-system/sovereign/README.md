# Sovereign Native Appearance Adapters

VentuSample uses native Qt Widgets controls and C++ theme adapters. This
directory contains no browser theme or browser component runtime.

- `sovereign.tokens.json`: canonical semantic appearance tokens.
- `sovereign.qss`: optional native Qt Widgets stylesheet.
- The product's C++ Qt theme adapters remain in `src/mora_theme.cpp`,
  `src/ventu_concept_theme.cpp` and `src/ui_ux.cpp`.

## Qt Widgets

Load `sovereign.qss` through `QApplication::setStyleSheet()` only when a
host profile explicitly opts into the shared Qt adapter. Product widgets keep
their domain-specific palette roles.

The native visual contract uses dark graphite surfaces, white-first
hierarchy, signal-yellow primary actions, semantic audio-meter colors, visible
focus and keyboard navigation.

No HTML, CSS, JavaScript, WebView or browser theme is part of VentuSample.
