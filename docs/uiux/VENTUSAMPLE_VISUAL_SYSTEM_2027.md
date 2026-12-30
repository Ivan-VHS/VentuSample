# VentuSample — Visual System 2027

## Visual direction

VentuSample uses the shared MORA desktop frame: Obsidian `#050505`, Carbon `#101010`, Graphite `#181818`, Chalk `#F7F7F5`, Ash `#D7D7D2`, Smoke `#A2A29C`, Iron `#343434`, Signal Yellow `#FFE600`, and Soft Signal `#FFF29A`. The crate / chop / print material illustrations remain a product-local accent, not a competing global shell.

## Working-surface inventory

- **Main workstation:** title/header, theme selector, signal graphic, generation controls, output state, status and log.
- **Generator workspace:** style, target, key, scale, sampler, timbre, tempo, bars, variation and deterministic seed.
- **DSP and processing controls:** swing, density, grit, saturation, stereo, high/low-pass, dither and normalization.
- **Reference analysis:** WAV selection, Music DNA analysis, influence controls and explicit apply action.
- **DAW workspace:** arrangement and mixer tabs; current limitations remain documented rather than presented as finished tools.
- **Production surfaces:** CineForge, Creative Pack, stochastic tools, audio script, quantum lab, MIDI export, suite panels and plugin manager.
- **Dialogs and auxiliary windows:** theme-aware palettes for script, export, presets, analysis, creative packs, mixer/DAW tools and other app-owned dialogs.
- **Preferences:** appearance, motion, font scale, BPM sync, Eco Visuals, reduced motion and generator defaults.

## Component rules

- The QSS theme is installed by `MainWindow::applyTheme()` and uses the selected MORA palette; custom material widgets receive that same palette through `applyMaterialPalette()`.
- Main panels use consistent 12px corners; controls use 9px; interactive targets remain at least 44px.
- Yellow communicates selected, focused and primary states; error, warning, analysis and audio-meter semantics retain their own labels and roles.
- Dense parameter panels stay opaque and aligned. Decorative texture remains limited to the existing custom material components.
- Theme changes are applied on the GUI thread. Audio callbacks and DSP processing remain presentation-free.
- The existing product-local Lobster Noir preset remains an optional user-selected appearance; new installations and the normal MORA preset use the shared palette.

## Boundaries

This is a presentation update only. It does not add DAW features or change audio routing, sample rendering, DSP, the generator contract, plugin hosting, or the documented list of incomplete workstation capabilities.
