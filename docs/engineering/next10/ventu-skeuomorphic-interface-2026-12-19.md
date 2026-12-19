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
| 3 | Add CrateGraph semantic theme | All 15 palette fields initialized; preserve all legacy theme values and bool API; append enum value to preserve prior ordinals | Saved user selections must remain valid | High | Verified |
| 4 | Apply tactile Qt widget states | Chassis, bevelled panels, inset fields, raised/pressed controls, fader-style sliders, LED/status hierarchy in MainWindow QSS | QSS behavior varies by native style; keep standard widgets | Medium | Verified |
| 5 | Update visible identity and defaults | CrateGraph selector and product strapline; old saved theme IDs remain available | Existing saved theme is not silently overwritten | High | Verified |
| 6 | Add theme contract coverage | Material test asserts CrateGraph tokens, legacy palette tokens and compatibility wrappers; compiled and executed locally | Theme test target may build separately from Qt desktop | High | Verified |
| 7 | Document actual and deferred motifs | Material spec maps existing UI and explicitly defers unsupported tape/waveform/pad/transport surfaces | Decorative mockups can be mistaken for implemented features | High | Verified |
| 8 | Build and run focused native tests | Header-only material test passed; full Qt Widgets CMake build unavailable locally because Qt 6 Widgets is not installed | Windows/Linux CI is the next native compile evidence | Medium | Partially blocked |
| 9 | Review diff and visual states | Source re-fetched and checked; reduced-motion/DSP surfaces untouched; static visual preview rendered and inspected | Native platform rendering still needs Windows HiDPI review | Medium | Verified / native visual pending |
| 10 | Open review PR and report verification | PR #484 opened against current main; 40 checks observed, 37 still queued at first status poll | Do not merge or claim deployment without green evidence | High | In progress |

## Scope boundary
This is a presentation-only change. It must preserve DSP, random seeds, rendering, MIDI/WAV formats, worker-thread lifecycle, presets and offline-only product boundaries. No tape transport, waveform editor, real-time device, recording path or VST/AU hosting is introduced.

## Verification record
- Repository inspection: complete against main at 5b2088d4476ac1fb07d41bb351ba4c369610f1bc.
- Local Qt availability: not detected in the current execution environment.
- Branch was created from current main; the older design/crategraph-identity branch is 21 commits behind and is not used as a base.


## Implementation and verification update — 2026-12-19
- PR: https://github.com/Ivan-VHS/VentuSample/pull/484 (open; not merged).
- Changed files: src/mora_theme.hpp, src/mainwindow.cpp, tests/test_ui_materials.cpp, docs/uiux/SKEUOMORPHIC_MATERIAL_SYSTEM_V1.md, this forecast.
- The new CrateGraph theme is appended to the Theme enum to preserve prior enum ordinals. Existing Light/Dark/Amber/Imperial palette constants were retained exactly; the legacy boolean palette wrapper remains.
- Local command: g++ -std=c++20 -Wall -Wextra -Wpedantic -Werror -I/tmp/ventu-check/src /tmp/ventu-check/tests/test_ui_materials.cpp -o /tmp/ventu-check/test_ui_materials && /tmp/ventu-check/test_ui_materials — PASS.
- Native Qt 6 Widgets build and real desktop screenshot remain unverified here because Qt 6 Widgets is unavailable. A browser-rendered visual composition preview was made separately and is not a native app screenshot.
- Current PR check snapshot for head 51d78cbb8fcc158a8dd04f622339054c012c8bea: 36 check-runs total, 33 queued/pending and 3 skipped. Windows 11 native Qt desktop build, Linux DSP + Qt desktop build, C++20 DSP tests and Build and capture VentuSample are queued. PR is open, mergeable=true, mergeable_state=unstable, merged=false. Recheck after CI starts.
