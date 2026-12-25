# VentuSample adaptive desktop interface — 2027

## Product direction

VentuSample keeps one stable workstation identity while adapting its layout to the available logical width. Navigation and core generation actions stay predictable; secondary presentation elements give way before controls become cramped. This takes the practical part of adaptive-interface design into a desktop production tool without turning the workspace into a constantly moving dashboard.

## Desktop breakpoints

All thresholds are Qt logical pixels, not physical panel pixels. Qt 6 applies the operating system's high-DPI scale to widgets and screen geometry.

| Available workspace width | Layout behavior |
| --- | --- |
| 1360 px and wider | Full workstation; inspector remains visible unless a focused DAW/plugin workspace is active. |
| 1160–1359 px | Inspector collapses; generator parameter groups retain side-by-side layout. |
| 900–1159 px | Inspector collapses; sound profile/structure and rhythm/processing cards stack vertically. |
| 760–899 px | Quick actions become a vertical action rail; decorative signal artwork and secondary identity text are hidden. |
| Below 760 px | Export path and export actions stack; outer margins and spacing reduce while all controls remain reachable by scrolling. |

The main window can start at 680 × 460 logical pixels on constrained monitors. Initial sizing uses the primary screen's available work area. When the window moves to another display, it is resized and repositioned only if it no longer fits that display.

## Operating-system behavior

- **Windows:** Qt 6 native per-monitor DPI support is used; no global scale factor is forced. The app selects an installed UI font and falls back through the system font stack.
- **macOS:** the same Qt Widgets layout uses native screen geometry and prefers SF system fonts when available. Qt's native menu and dialog integration remains available.
- **Linux:** the same Qt Widgets target uses logical display geometry and prefers Inter/Noto Sans/Ubuntu/DejaVu when installed. Native file and directory dialogs remain Qt/platform-managed.

The implementation does not hard-code physical pixels or depend on one monitor scale. User-selected OS scaling remains authoritative.

## Visual system

The Noir / Signal Yellow language keeps a restrained high-contrast surface hierarchy, readable control boundaries, visible focus states, reduced decorative density, and a clear primary-action treatment. Typography has explicit cross-platform fallback families. The UI avoids neon effects and heavy faux-hardware styling.

## Functional invariants

Responsive changes affect layout only. Generator parameters, presets, deterministic seed behavior, Music DNA analysis, WAV/MIDI export, plugin launchers, DAW controls, result files, logs, theme selection, keyboard shortcuts, and accessible labels retain their existing widgets and signal connections.

## Verification matrix

Run the Qt desktop configure/build/self-test on:
- Windows 10/11 with 100%, 125%, 150%, and 200% display scaling.
- macOS on standard and Retina displays.
- Linux/X11 and Linux/Wayland at 100%, 125%, and 150% scale where available.
- 1366 × 768, 1920 × 1080, 2560 × 1440, and 4K work areas.
- Window resize, tiled/snap layouts, and dragging between monitors with different scale factors.

Build with the repository's `desktop-release` CMake preset and run `VentuSample --self-test`. The platform matrix must be completed by CI or release testing; source-level changes alone do not prove that every OS/display combination has been executed.
