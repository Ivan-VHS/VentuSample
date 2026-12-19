# NEXT-10 — VentuSample skeuomorphic workstation
Date: 2026-12-19
Branch: design/crategraph-identity-skeuomorphic-2026-12-19

## Known / Inferred / Unknown
- Known: the shipped desktop surface is Qt 6 Widgets; theme selection and QSS live in MainWindow; the generator remains local and offline.
- Known: the product identity direction is CrateGraph; the requested product palette is coffee-bean, lobster-pink, black, night-bordeaux and graphite.
- Known: the 50-point reference includes several physical/editor metaphors whose corresponding product surfaces do not yet exist.
- Inferred: tactile material treatment should be applied to existing controls and panels without implying unimplemented tape transport, waveform editing, recording or hardware.
- Unknown: native appearance on Windows HiDPI screens and the presence of Qt 6 in this execution environment.

## Ten-stage rolling horizon
| # | Outcome | Dependency / acceptance gate | Risk / contingency | Confidence | Status |
|---|---|---|---|---|---|
| 1 | Inspect Qt window, theme, UI contract and existing tests | Read AGENTS, workstream map, main window, theme and material test | Existing branches may be stale; use current main as base | High | Verified |
| 2 | Record palette and skeuomorphic design contract | Palette values exact; distinguish implemented controls from absent editor surfaces | Avoid fake functionality and false hardware claims | High | Verified |
| 3 | Add CrateGraph semantic theme | All 15 palette fields initialized; preserve all legacy themes and bool API | Default-theme migration must retain saved user selection | High | In progress |
| 4 | Apply tactile Qt widget states | Bevelled panels, inset fields, raised/pressed controls, fader-style sliders, LED/status hierarchy | QSS behavior varies by native style; keep standard widgets | Medium | Ready |
| 5 | Update visible identity and defaults | CrateGraph selector and product strapline; persisted old selections remain available | Existing saved theme should not be silently overwritten | High | Ready |
| 6 | Add theme contract coverage | Material test asserts new tokens and legacy palette preservation | Theme test target may build separately from Qt desktop | High | Ready |
| 7 | Document actual and deferred motifs | Every claim maps to current UI; unsupported tape/waveform/recording remain explicitly deferred | Decorative mockups can be mistaken for implemented features | High | Ready |
| 8 | Build and run focused native tests | CMake configure/build and CTest for material tests; desktop target when Qt is available | Current environment may not contain Qt 6 | Medium | Predicted |
| 9 | Review diff and visual states | Normal/hover/pressed/disabled/focus states and reduced-motion compatibility inspected | Native platform rendering still needs Windows HiDPI review | Medium | Predicted |
| 10 | Open review PR and report verification | Branch review PR, CI checks and known unverified items | Do not merge or claim deployment without green evidence | High | Predicted |

## Scope boundary
This is a presentation-only change. It must preserve DSP, random seeds, rendering, MIDI/WAV formats, worker-thread lifecycle, presets and offline-only product boundaries. No tape transport, waveform editor, real-time device, recording path or VST/AU hosting is introduced.

## Verification record
- Repository inspection: complete against main at 5b2088d4476ac1fb07d41bb351ba4c369610f1bc.
- Local Qt availability: not detected in the current execution environment.
- Branch was created from current main; the older design/crategraph-identity branch is 21 commits behind and is not used as a base.
