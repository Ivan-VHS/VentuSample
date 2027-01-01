# VentuSample Native Design System

The product shares a restrained visual language while keeping audio-domain
measurements and user-authored media semantically intact. The design directory
contains versioned reference documents and native theme data; it is not a
browser styling layer.

## Native implementation sources

- `native-application-2026.tokens.json`: spacing, surfaces, typography
  fallbacks, icon geometry, accessibility and rendering guidance.
- `ivhs-color-system-v1.json`: semantic palette data.
- `ui-resolution-layout-v2.json`: layout and responsive behavior contract.
- `design-system/sovereign/sovereign.tokens.json`: native shared theme tokens.
- `design-system/sovereign/sovereign.qss`: optional Qt Widgets adapter.
- `src/ui_ux.cpp`, `src/mora_theme.cpp` and
  `src/ventu_concept_theme.cpp`: product-owned Qt appearance and behavior.

Typography and concept documents remain as design references. Their executable
presentation rules belong to native Qt widgets, palettes, layouts and C++ theme
adapters.

## Interaction and accessibility contract

1. Use the documented spacing grid and semantic surface, text, border, accent,
   selection and focus roles.
2. Keep audio-domain colors (waveforms, meters, spectral plots and loudness
   ranges) meaningful; never recolor signal data for decorative consistency.
3. Every status must include text or a glyph in addition to color.
4. Maintain readable contrast, visible keyboard focus, accessible names and
   reduced-motion behavior.
5. Prefer native Qt controls and layouts. Do not introduce browser presentation
   files or WebView dependencies into the workstation.
6. Keep waveform, code, log, table and measurement surfaces opaque and legible.

These are shared patterns, not a mandate to make every product use the same screen layout.

Run the native Qt/C++ test suite and visual checks with the workstation host.
A token file or concept document is not evidence that a control is implemented;
the control must be connected to its native model and covered by tests.

## Ivan-VHS portfolio binding

This repository's product-specific authoring and interface profile is recorded in [ivan-vhs-project-profile.v1.json](ivan-vhs-project-profile.v1.json). It binds the shared Ivan-VHS visual and engineering grammar to this product's own runtime stack, domain vocabulary, accessibility rules and maturity boundaries.

The registered product palette remains authoritative. When present, [product-palette.v2.json](product-palette.v2.json) is the source of product surface and accent values. Shared signal yellow is a semantic cue, not a replacement accent. Do not recolor diagnostics, proofs, telemetry, waveforms or source media.

This file is an integration contract, not evidence that every legacy screen has been migrated. Production adoption requires a native adapter, owning-module tests and host verification.
