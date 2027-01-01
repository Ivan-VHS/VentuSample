# VentuSample — Hip-Hop Beat & Sample Pack Generator

**Create complete beats. Build cohesive sample packs. Keep every render reproducible.**

VentuSample is a native desktop production tool with two primary jobs:

1. **Beat Generator** — create full hip-hop loops from a musical profile, BPM, key, groove, sound character and seed. Explore deterministic variations, audition the results and print the selected beat.
2. **Sample Pack Builder** — generate organized one-shot collections and reusable source material with consistent sound, filenames, WAV exports and a versioned manifest.

Everything in the application exists to make one of those two outcomes faster, better or easier to verify. Arrangement, chopping, sound design, DSP, analysis, MIDI, mastering and playback are supporting capabilities — not competing product destinations.

## The main creative flow

```text
Choose a direction
  → select a hip-hop profile, tempo, key and groove
  → generate a beat or sample-pack variation
  → audition and compare takes
  → refine the pocket, source, texture and balance
  → export WAV + MIDI (when applicable) + pack manifest
```

The shared C++20/C11 engine renders locally and uses explicit seeds and parameters for repeatable output. The pack generator records the settings and output files in versioned metadata. Source audio is treated as user-provided material and is not silently overwritten or uploaded.

- **Engine:** [src/](src/) · [engines/](engines/) · [native/](native/) · [native-autofill/](native-autofill/)
- **Workstation:** [studio/](studio/) · [ui/](ui/) · [control-center/](control-center/) · [mobile/](mobile/) · [mini-apps/](mini-apps/)
- **Game audio runtime:** [C11 provider ABI](include/ventusample/game_audio.h) · [runtime contract](docs/GAME_AUDIO_RUNTIME_V1.md) · [tests](tests/test_game_audio.c)
- **Audio resources:** [assets/](assets/) · [presets/](presets/) · [config/](config/) · [vocabulary/](vocabulary/) · [data/](data/)
- **Contracts + QA:** [schemas/](schemas/) · [integrations/](integrations/) · [tests/](tests/) · [examples/](examples/)
- **Docs + design:** [docs/](docs/) · [design-system/](design-system/) · [site/README.md](site/README.md)
- **Tooling + governance:** [.github/](.github/) · [automation/](automation/) · [scripts/](scripts/) · [tools/](tools/) · [cmake/](cmake/) · [.architecture/](.architecture/) · [.vhs/](.vhs/)
## Ventu DAW v1

### Beat Generator

Build a complete loop or work on its musical layers:

- Full Loop, Melody, Drums and Bass targets.
- Fourteen procedural hip-hop and adjacent style profiles.
- BPM, key, scale, bars, swing, snare placement, triplet rolls and micro-humanization.
- Seeded variations for side-by-side creative decisions.
- Offline texture, filtering, saturation, stereo and bus processing.
- WAV print and optional MIDI sidecar export.

### Sample Pack Builder

Create a collection rather than a single render:

V1 is a real, limited DAW foundation, not a claim of feature parity with established workstations. The desktop UI supports explicit versioned `.ventu` project save/load with embedded source audio, track and bus routing, takes, comp regions, automation and master gain. A 60-second recovery snapshot is written off the UI thread when recording is stopped; at the next launch Ventu validates the snapshot and prepares its audio graph before offering recovery. The snapshot is retained across shutdown until the user explicitly restores or dismisses it, or successfully saves/opens another project. Autosave pauses during recording and does not silently discard unsupported processor state. Undo/redo in the main multitrack arrangement, waveform rendering/editing, clip drag/trim/fades, grid/snap, loop/punch regions, MIDI playback/recording/instruments, a piano roll, send/automation lane editors, native VST3 editor embedding, plug-in state persistence, automatic plug-in delay compensation, sidechain/multi-bus plug-in layouts and high-quality sample-rate conversion remain future work. To prevent silent loss, V1 refuses to save a project while native audio processors are inserted; their versioned state contract is not yet implemented.

The product roadmap prioritizes cohesion across the pack: useful coverage, consistent loudness and tone, clean file organization, sensible variation and a trustworthy manifest.

## Budget planner v1

The native desktop app includes a lightweight budget-planning workspace under **File → Budget Planner**. It is backed by the portable `ventusample_budget_planner` C++20 library rather than UI-only calculations.

- Six editable spending categories with an explicit total limit in UAH.
- Seven built-in allocation scenarios, including weekly balance, groceries, transport, household, learning, leisure and reserve.
- Live planned-total, remaining-balance and budget-usage calculations.
- Over-budget states are surfaced immediately; invalid inputs and unknown scenarios do not overwrite the current allocation.
- The module is covered by the `ventusample-budget-planner` CTest target.

The planner is a local allocation helper, not a bank integration, accounting ledger, payment service or financial advice tool.

## What the generator produces

The existing CRATE workflow supplies the shared production language for source selection, chopping, pocket, drums, loops, texture and print. The sample workbench, offline DSP rack, quality analysis, MIDI export, playback and arrangement tools support the two primary workflows.

The multitrack DAW and optional plug-in hosting remain secondary tools. They do not define the home screen, the primary navigation or the release promise. See [Ventu DAW Studio v1](docs/VENTU_DAW_STUDIO_V1.md) for its explicit implementation boundaries.

Application/game/OS sound-pack creation through Creative Pack Foundry is an auxiliary workflow, not the main Sample Pack Builder.

## Product contract and implementation

- [Product direction: Beat + Pack first](docs/PRODUCT_DIRECTION_PACKS_BEATS_V1.md)
- [Product system](PRODUCT_SYSTEM.md)
- [Feature matrix and implementation boundaries](docs/FEATURES.md)
- [CRATE production workflow](docs/CRATE_PRODUCTION_SUITE.md)
- [Pack schema v3](schemas/ventusample.pack.v3.schema.json)
- [Architecture map](PROJECT_ATLAS.md)

The product contract is recorded in [product-core/product-direction.v1.json](product-core/product-direction.v1.json) and checked by the `ventusample-product-direction` test. Product claims must stay aligned with code, schemas, fixtures and tests; a screen or document alone does not count as implementation evidence.

## Technology and requirements

- CMake 3.21 or newer.
- C++20 and C11 toolchains.
- Qt 6 Widgets for the native desktop application.
- Optional .NET 10 SDK for the additional full-song composition engine.

Neural model weights are not bundled. The primary beat and pack generation path is local and procedural; optional components must not be required for its core build.

## Build and test

The native Qt desktop is built and tested on Linux and Windows by [VentuSample Native Desktop](.github/workflows/ventusample-native-desktop.yml), including DAW, persistence, offline print and offscreen workstation smoke tests. The actual pass/fail evidence is the workflow result in GitHub Actions.

~~~bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DVENTU_BUILD_TESTS=ON
cmake --build build --parallel
ctest --test-dir build --output-on-failure
```

The native core remains buildable without optional .NET components. The Qt desktop target is enabled when a compatible Qt 6 installation is available.

## 2026 automated quality and delivery gate

Every native render now enters an automatic correction and verification loop before export: per-channel DC removal, linked 8× true-peak limiting, stereo mono-compatibility correction when measured phase risk requires it, then a fresh quality analysis. The final pack gate reconciles the actual WAV bytes with the native v2/v3 manifest and SHA-256 evidence.

Release outcomes are **PASS** or **BLOCKED** only. Ventu has no human-review, manual-audition or approval queue. Safe defects are corrected automatically; irrecoverable defects block the render. Native procedural packs receive first-party provenance automatically. Imported source audio requires machine-readable license and derivative-permission metadata or commercial release is blocked.

See [Industry Conformance 2026](docs/INDUSTRY_CONFORMANCE_2026.md) and the [PCM24 delivery profile](profiles/industry-2026.sample-pack.v1.json).

## Project scope

VentuSample owns music production, sample generation, offline synthesis and audio rendering in this project family. Other applications can consume exported audio or machine-verified pack data without embedding a second production engine.

## Music Style Atlas

The [VentuSample Universal Music Style Atlas](docs/MUSIC_STYLE_ATLAS_V1.md) provides a complete three-column family → genre → style table. Its canonical, versioned registry is [vocabulary/music_style_atlas.v1.json](vocabulary/music_style_atlas.v1.json), validated against [the JSON Schema](schemas/music-style-atlas.v1.schema.json). Only the 14 explicitly mapped generator profiles are currently render-supported; all other rows are catalog vocabulary.

## Documentation

- [Audio-domain ownership](docs/AUDIO_DOMAIN_OWNERSHIP.md) — VentuSample is the exclusive owner of audio creation, DSP, playback and native audio extensions.
- [HopeYouRise semantic cue handoff](docs/HYR_GAME_AUDIO_CUE_HANDOFF_V1.md) — versioned cue metadata and bounded game-to-audio handoff.
- [HopeYouRise editor cue dock handoff](docs/HYR_EDITOR_AUDIO_CUE_DOCK_HANDOFF_V1.md) — editor ownership and cue-authoring contract.
- [Zig audio extension boundary](docs/HYR_ZIG_AUDIO_EXTENSION_BOUNDARY_V1.md) — native extension ownership and ABI boundary.

Run `python tools/repository_atlas.py` to create `ATLAS.md`, a GitHub-renderable repository map. Run `python tools/repository_atlas.py --check` to validate discovered architecture JSON files.

The [three-level music style catalogue](docs/MUSIC_STYLE_CATALOG.md) provides the **Family → Genre → Style** browser. Its versioned vocabulary is in [catalog/music-style-catalog.v1.json](catalog/music-style-catalog.v1.json); it is validated by `python tools/validate_music_style_catalog.py`.

## Contributing and license

Project persistence: [Ventu DAW Project Format v1](docs/DAW_PROJECT_FORMAT_V1.md) · Reaper operation policy: [project_store.rpr](reaper-ops/project_store.rpr). The Reaper runtime conformance test is pinned in [its workflow](.github/workflows/reaper-project-store.yml). See [CONTRIBUTING.md](CONTRIBUTING.md), [SECURITY.md](SECURITY.md) and [LICENSE](LICENSE).
