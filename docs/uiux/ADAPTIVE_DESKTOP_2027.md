# VentuSample adaptive desktop interface — 2027

## Product direction

VentuSample keeps one stable workstation identity while adapting its layout to available logical width. Navigation and core generation actions stay predictable; secondary presentation gives way before controls become cramped.

## Generator page composition

The generator page uses a deliberate production sequence:

1. **Command bar:** save/load profile, open the plug-in workstation, and adjust motion settings.
2. **Sound profile + structure:** genre, target, key, scale, sampler, timbre, sample rate, BPM, length, variations, seed and timing/compression controls share the first workspace row.
3. **Rhythm + processing:** swing, density, grit, saturation and stereo sit beside filters, humanization, vinyl, stochastic processing, dither and MIDI options.
4. **Source + Music DNA:** source selection, mix, pitch, chop grid, reference analysis and influence controls occupy a dedicated full-width stage.
5. **Instrument + export:** the VTI recipe and output/render actions share the final row on larger layouts and stack on compact layouts.

All existing widget instances, signal handlers, parameter serialization, audio generation and export paths are retained. Only layout ownership and widget placement change.

## Responsive layout rules

All thresholds are Qt logical pixels, not physical panel pixels. Qt 6 applies the operating system's high-DPI scale to widget geometry.

| Available generator workspace width | Layout behavior |
| --- | --- |
| 1180 px and wider | VTI instrument and export cards share the last row. |
| 1120–1179 px | The instrument and export cards stack; core sound and rhythm rows remain side by side. |
| 960–1119 px | Sound profile/structure and rhythm/processing stack; the source form also switches to its compact three-column arrangement. |
| 820–959 px | Source form stays compact; decorative signal artwork and secondary identity text are hidden. |
| 760–819 px | Quick actions become a vertical action rail; the source form remains in its compact three-column arrangement. |
| Below 760 px | Export path and export actions stack; page spacing and margins reduce while the scroll area retains access to all controls. |

The inspector appears only on wide workspaces (window content width 1680 logical pixels or more) and is hidden on the DAW and plug-in workspaces. Breakpoints are calculated from the width left for the generator after accounting for the inspector, avoiding a resize feedback loop.

The main window can start at 680 × 460 logical pixels on constrained monitors. Initial sizing uses the primary screen's available work area. When the window moves to another display, it is resized and repositioned only if it no longer fits that display.

## Operating-system behavior

- **Windows:** Qt 6 native per-monitor DPI support is used; no global scale factor is forced. The app selects an installed UI font and falls back through the system font stack.
- **macOS:** the same Qt Widgets layout uses native screen geometry and prefers SF system fonts when available. Qt's native menu and dialog integration remains available.
- **Linux:** the same Qt Widgets target uses logical display geometry and prefers Inter/Noto Sans/Ubuntu/DejaVu when installed. Native file and directory dialogs remain Qt/platform-managed.

The implementation does not hard-code physical pixels or depend on one monitor scale. User-selected OS scaling remains authoritative.

## Visual system

The Noir / Signal Yellow language keeps a restrained high-contrast surface hierarchy, readable control boundaries, visible focus states, reduced decorative density and a clear primary-action treatment. Typography has explicit cross-platform fallback families. The UI avoids neon effects and heavy faux-hardware styling.

## Functional invariants

Responsive changes affect layout only. Generator parameters, presets, deterministic seed behavior, Music DNA analysis, WAV/MIDI export, plugin launchers, DAW controls, result files, logs, theme selection, keyboard shortcuts and accessible labels retain their existing widgets and signal connections.

## Verification matrix

Run the Qt desktop configure/build/self-test on:
- Windows 10/11 with 100%, 125%, 150% and 200% display scaling.
- macOS on standard and Retina displays.
- Linux/X11 and Linux/Wayland at 100%, 125% and 150% scale where available.
- 1366 × 768, 1920 × 1080, 2560 × 1440 and 4K work areas.
- Window resize, tiled/snap layouts, and dragging between monitors with different scale factors.

Build with the repository's `desktop-release` CMake preset and run `VentuSample --self-test`. The platform matrix must be completed by CI or release testing; source-level changes alone do not prove that every OS/display combination has been executed.
