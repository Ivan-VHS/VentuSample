# NEXT-10 — VentuSample visual profile 2026

## Outcome
Refine the Qt audio workstation into a luxury creative surface while preserving audio-domain identity, native control behavior and DSP/render isolation.

## Ten stages
1. **Audit Qt theme source** — inspect mora/theme.json, src/mora_theme.hpp, stylesheet and UI tests; gate: consumed source identified.
2. **Palette and semantic roles** — preserve violet action, teal focus and audio signals where declared; gate: no brand/status collision.
3. **Workstation composition** — browser, central session/waveform, inspector and transport; gate: hierarchy maps to real widgets.
4. **Waveform provenance** — bind visuals to actual preview/render data; gate: no generated placeholder waveform.
5. **Meter semantics** — units, peak/hold and stale state; gate: displayed metrics have real providers.
6. **Parameter surfaces** — groups, ranges, presets A/B and export; gate: UI reflects actual parameter contracts.
7. **Motion safety** — GUI-thread-only microfeedback; gate: no UI work in audio callbacks.
8. **Accessibility** — focus, touch target, DPI, contrast and Reduced Motion; gate: main flows pass.
9. **Audio and UI tests** — existing DSP/generator suite plus theme checks; gate: outputs unchanged.
10. **Capture/PR** — fresh app screenshot and source update; gate: visual evidence is genuine.

## Known / Inferred / Unknown
- Known: Qt 6 workstation and native MORA palette adapter exist; C++20 DSP remains the product exception.
- Inferred: most quality gains can be made in presentation and token parity.
- Unknown: current rendered screenshots and exact platform build availability.

## Boundaries
No changes to DSP parameters, sample output, export format, audio thread ownership or plugin lifecycle.
