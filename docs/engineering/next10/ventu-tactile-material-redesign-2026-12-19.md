# NEXT-10 — VentuSample tactile material redesign
Date: 2026-12-19
Branch: design/ventusample-physical-materials-2026-12-19

## Known / Inferred / Unknown
- Known: current main uses Qt 6 Widgets and the product-owned Lobster Noir palette.
- Known: current panels are plain QGroupBox widgets; parameter strips are QSlider widgets; primary actions are QPushButton widgets; toggles are QCheckBox widgets.
- Known: the requested scope is a real material-feel redesign, not merely a new color theme.
- Known: VentuSample remains a local deterministic offline renderer. UI materials must not invent tape transport, live audio hardware, recording or real-time DAW capabilities.
- Inferred: custom QPainter widgets can give consistent physical surfaces without image textures, network assets or a GPU dependency.
- Unknown: Qt 6 desktop toolchain is not installed in this execution environment; Windows/Linux CI will be the native compile authority.

## Ten-stage rolling horizon
| # | Outcome | Dependency / acceptance gate | Risk / contingency | Confidence | Status |
|---|---|---|---|---|---|
| 1 | Inspect current main and UI ownership | AGENTS, workstream map, continuity rules, Qt source and CMake reviewed | Concurrent ecosystem commits may supersede old design branch | High | Verified |
| 2 | Define the material metaphor | Powder-coated chassis, brushed metal panels, rubber switch caps, recessed fader wells and glass-like lamps; palette remains Lobster Noir | Avoid a generic neumorphic gradient-only treatment | High | Verified |
| 3 | Implement reusable painted surfaces | QPainter widgets produce deterministic texture, screws, bevels and tactile controls | Paint must remain bounded and avoid per-frame expensive allocations | High | Ready |
| 4 | Integrate native controls | Existing QGroupBox/QPushButton/QSlider/QCheckBox behavior and signals remain intact | Preserve style metrics, mouse hit geometry and keyboard activation | High | Ready |
| 5 | Apply materials to primary workstation | Chassis, all cards, sliders, action buttons and toggles use physical components | Dialogs and secondary surfaces should not become inconsistent | Medium | Predicted |
| 6 | Add widget behavior/render test | Offscreen Qt test exercises click, toggle, slider and non-flat render output | CI may not ship offscreen platform plugin; make test headless-safe | Medium | Predicted |
| 7 | Document actual material system | Finish, geometry, contrast and supported/deferred metaphors are explicit | Do not claim unsupported waveform editor, VU, tape or patch bay | High | Predicted |
| 8 | Build desktop and test suite | Qt 6 Windows/Linux CI compiles and runs widget tests | Local Qt absence remains a verification limit | Medium | Predicted |
| 9 | Inspect screenshot and refine material depth | CI screenshot or native preview shows texture, bevel, fasteners and tactile states | If CI screenshot tooling is unavailable, provide source-backed preview and disclose | Medium | Predicted |
| 10 | Replace stale theme PR with current-main review | Open PR against current main; close older superseded PR; report all gates truthfully | Never claim merge/deploy before review and green CI | High | Predicted |

## Scope boundary
Presentation-only. Keep audio engine, DSP algorithms, deterministic seeds, preset serialization, worker scheduling, MIDI/WAV contracts and offline-only capability boundary unchanged.
