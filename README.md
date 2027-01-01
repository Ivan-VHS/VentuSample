# VentuSample: Native Hip-Hop Sample and Music Workstation

> **Shared style canon:** [Ivan-VHS / Infernal Systems](IVAN_VHS_STYLE_MANIFESTO.md) · [AI context](SYSTEM_CONTEXT.prompt)


**Windows release trust:** tag builds can Authenticode-sign the application and setup installer before publication, retaining GitHub provenance attestations. See [release trust guidance](docs/RELEASE_TRUST.md); this does not bypass SmartScreen or antivirus scanning.

![Ivan-VHS](assets/ivan-vhs-brand.svg)

> **Project Atlas:** [Native Markdown architecture map](PROJECT_ATLAS.md) · [Native Qt Control Center guide](CONTROL_CENTER.md)


**Deterministic sample creation and multitrack audio production.**
[English](README.md) · [简体中文](README.zh-CN.md) · [Русский](README.ru.md) · [Українська](README.uk.md)

- **Engine:** [src/](src/) · [engines/](engines/) · [native/](native/) · [native-autofill/](native-autofill/)
- **Workstation:** [studio/](studio/) · [ui/](ui/) · [control-center/](control-center/) · [mobile/](mobile/) · [mini-apps/](mini-apps/)
- **Game audio runtime:** [C11 provider ABI](include/ventusample/game_audio.h) · [runtime contract](docs/GAME_AUDIO_RUNTIME_V1.md) · [tests](tests/test_game_audio.c)
- **Audio resources:** [assets/](assets/) · [presets/](presets/) · [config/](config/) · [vocabulary/](vocabulary/) · [data/](data/)
- **Contracts + QA:** [schemas/](schemas/) · [integrations/](integrations/) · [tests/](tests/) · [examples/](examples/)
- **Docs + design:** [docs/](docs/) · [design-system/](design-system/) · [site/README.md](site/README.md)
- **Tooling + governance:** [.github/](.github/) · [automation/](automation/) · [scripts/](scripts/) · [tools/](tools/) · [cmake/](cmake/) · [.architecture/](.architecture/) · [.vhs/](.vhs/)
## Ventu DAW v1

The VentuSample Studio home screen follows a three-column 16:9 workstation composition: Neural Prompt & Timbre Lab on the left, Arrangement / Multi-Track plus Spectral Waveform in the centre, and the generated Sample Library / Generation History on the right. The top transport row provides Studio Home / Live DAW / DSP Rack navigation; a five-item workspace bar switches the Profile, Rhythm, Process, Chop / Source and Render / Print parameter pages. The creative brief is informational; explicit parameters continue to control deterministic rendering.

The Ventu DAW tab adds a device-connected multitrack workflow to the existing generator:

- Create audio tracks and buses; import bounded PCM16 WAV audio as timeline clips.
- Keep alternate takes on a clip and choose which take is active.
- Play the arrangement through the selected output device. Select input/output devices explicitly.
- Arm an audio track and capture a new take from the selected input. Recording starts only when the user activates the transport.
- Control channel gain, pan, mute, solo, record arm and output-bus routing; adjust master gain and observe peak/RMS meters.
- Print the shared project mix to PCM16 WAV through Ventu's linked true-peak offline mastering path.
- Optionally insert native VST3 audio effects and edit their normalized parameters when the official Steinberg SDK host is enabled.

The portable C++20 project graph also supports pre/post-fader sends, gain/pan automation lanes, ordered track/master insert chains and processor latency/tail reporting. The first desktop mixer exposes the basic channel controls; send and automation editors remain future UI work.

### V1 boundaries

V1 is a real, limited DAW foundation, not a claim of feature parity with established workstations. The desktop UI supports explicit versioned `.ventu` project save/load with embedded source audio, track and bus routing, takes, comp regions, automation and master gain. A 60-second recovery snapshot is written off the UI thread when recording is stopped; at the next launch Ventu validates the snapshot and prepares its audio graph before offering recovery. The snapshot is retained across shutdown until the user explicitly restores or dismisses it, or successfully saves/opens another project. Autosave pauses during recording and does not silently discard unsupported processor state. Undo/redo in the main multitrack arrangement, waveform rendering/editing, clip drag/trim/fades, grid/snap, loop/punch regions, MIDI playback/recording/instruments, a piano roll, send/automation lane editors, native VST3 editor embedding, plug-in state persistence, automatic plug-in delay compensation, sidechain/multi-bus plug-in layouts and high-quality sample-rate conversion remain future work. To prevent silent loss, V1 refuses to save a project while native audio processors are inserted; their versioned state contract is not yet implemented.

DAW imports currently use the existing bounded PCM16 WAV loader and clips in one session must share a sample rate. The audio-device adapter preallocates fixed blocks and keeps file/UI work out of its QIODevice methods, but Qt and OS audio backends are not represented as hard-real-time certified. Plug-ins execute native code in-process; load only trusted modules.

## Budget planner v1

The native desktop app includes a lightweight budget-planning workspace under **File → Budget Planner**. It is backed by the portable `ventusample_budget_planner` C++20 library rather than UI-only calculations.

- Six editable spending categories with an explicit total limit in UAH.
- Seven built-in allocation scenarios, including weekly balance, groceries, transport, household, learning, leisure and reserve.
- Live planned-total, remaining-balance and budget-usage calculations.
- Over-budget states are surfaced immediately; invalid inputs and unknown scenarios do not overwrite the current allocation.
- The module is covered by the `ventusample-budget-planner` CTest target.

The planner is a local allocation helper, not a bank integration, accounting ledger, payment service or financial advice tool.

## What the generator produces

The generator turns repeatable configurations into local audio files and versioned pack metadata. Under the same supported implementation, inputs and seed are intended to reproduce the same generated result.

![VENTUSAMPLE — visual concept board](docs/uiux/concept-board.svg)

> **Visual concept:** [Open board](docs/uiux/concept-board.svg) · [Refresh specification](docs/uiux/CONCEPT_REFRESH_2026.md) · [16:9 native workstation specification](docs/uiux/NEURAL_WORKSTATION_16X9.md). The SVG is a concept reference; consult the new specification for the current native implementation status.

**Visual atlas:** [Identity Profile](docs/visual-atlas/IDENTITY.md) · [Repository Atlas (SVG)](docs/visual-atlas/atlas.svg) · [Tooling Map (SVG)](docs/visual-atlas/TOOLING.svg).


> **Experience system:** [IVHS Design System 2027](https://github.com/Ivan-VHS/Reaper/blob/chore/ivhs-experience-system-2026-12/docs/IVHS_DESIGN_SYSTEM_2027.md) · [Local product profile](docs/IVHS_EXPERIENCE_PROFILE.md)

![Ivan-VHS brand standard](assets/ivan-vhs-brand.svg)

The canonical portfolio lockup follows the **Ivan-VHS brand standard**. Product identity, interoperability references and third-party notices remain distinct.

> Portfolio map: [Ivan-VHS project portfolio](https://github.com/Ivan-VHS/Reaper/blob/main/docs/IVAN_VHS_PORTFOLIO_INDEX.md).
> **Unified experience:** [IVHS Unified Experience 2027](https://github.com/Ivan-VHS/Reaper/blob/main/docs/IVHS_UNIFIED_EXPERIENCE_2027.md)

> **Design convergence:** [IVHS Visual Convergence 2027](https://github.com/Ivan-VHS/Reaper/blob/main/docs/PORTFOLIO_DESIGN_CONVERGENCE_2027.md) · [Product naming](https://github.com/Ivan-VHS/Reaper/blob/main/docs/PRODUCT_NAMING_STANDARD.md)

> **Shared experience system:** [IVHS Modern Editorial 2027](https://github.com/Ivan-VHS/Reaper/blob/main/docs/IVHS_MODERN_EDITORIAL_2027.md).

VentuSample is a desktop audio workstation for arranging, recording, mixing and mastering audio, alongside its deterministic sample generator. Its portable engine combines C11 DSP components with a C++20 multitrack graph. The Qt 6 desktop application uses Qt Multimedia for explicit audio-device input/output; native VST3 effect hosting is optional and uses the official Steinberg SDK.

## Features

- Native desktop interface built with Qt 6 Widgets.
- C++20 and C11 core for procedural generation, sample handling and offline DSP.
- Seeded, reproducible stereo patterns across 14 hip-hop and adjacent style profiles.
- WAV import for PCM16, PCM24 and IEEE Float32 sources, with selectable 4/8/16/32 cuts per bar and semitone resampling.
- PCM16 WAV export with peak and RMS metadata.
- Pack manifests, bounded asset inspection and deterministic metadata comparison.
- Optional local C# music engine for arrangement and full-song rendering when the .NET 10 SDK is available.

## Technology and requirements

- CMake 3.21 or newer.
- C++20 and C11 toolchains.
- Qt 6 Widgets for the native desktop interface.
- .NET 10 SDK for the optional C# composition and rendering engine.

The CMake project can keep the native core buildable when the optional .NET SDK is unavailable. Neural model weights are not bundled; the music engine uses its documented procedural backend.

## Build and test

The native Qt desktop is built and tested on Linux and Windows by [VentuSample Native Desktop](.github/workflows/ventusample-native-desktop.yml), including DAW, persistence, offline print and offscreen workstation smoke tests. The actual pass/fail evidence is the workflow result in GitHub Actions.

~~~bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DVENTU_BUILD_TESTS=ON
cmake --build build --parallel
ctest --test-dir build --output-on-failure
~~~

The desktop target is enabled when a compatible Qt 6 installation is available. CMake reports when the optional .NET music engine is skipped.

## 2026 automated quality and delivery gate

Every native render now enters an automatic correction and verification loop before export: per-channel DC removal, linked 8× true-peak limiting, stereo mono-compatibility correction when measured phase risk requires it, then a fresh quality analysis. The final pack gate reconciles the actual WAV bytes with the native v2/v3 manifest and SHA-256 evidence.

Release outcomes are **PASS** or **BLOCKED** only. Ventu has no human-review, manual-audition or approval queue. Safe defects are corrected automatically; irrecoverable defects block the render. Native procedural packs receive first-party provenance automatically. Imported source audio requires machine-readable license and derivative-permission metadata or commercial release is blocked.

See [Industry Conformance 2026](docs/INDUSTRY_CONFORMANCE_2026.md) and the [PCM24 delivery profile](profiles/industry-2026.sample-pack.v1.json).

## Project scope

VentuSample owns music production, sample generation, offline synthesis and audio rendering in this project family. Other applications can consume exported audio or machine-verified pack data without embedding a second production engine.

## Documentation

- [Audio-domain ownership](docs/AUDIO_DOMAIN_OWNERSHIP.md) — VentuSample is the exclusive owner of audio creation, DSP, playback and native audio extensions.
- [HopeYouRise semantic cue handoff](docs/HYR_GAME_AUDIO_CUE_HANDOFF_V1.md) — versioned cue metadata and bounded game-to-audio handoff.
- [HopeYouRise editor cue dock handoff](docs/HYR_EDITOR_AUDIO_CUE_DOCK_HANDOFF_V1.md) — editor ownership and cue-authoring contract.
- [Zig audio extension boundary](docs/HYR_ZIG_AUDIO_EXTENSION_BOUNDARY_V1.md) — native extension ownership and ABI boundary.

Run `python tools/repository_atlas.py` to create `ATLAS.md`, a GitHub-renderable repository map. Run `python tools/repository_atlas.py --check` to validate discovered architecture JSON files.

The [three-level music style catalogue](docs/MUSIC_STYLE_CATALOG.md) provides the **Family → Genre → Style** browser. Its versioned vocabulary is in [catalog/music-style-catalog.v1.json](catalog/music-style-catalog.v1.json); it is validated by `python tools/validate_music_style_catalog.py`.

## Contributing and license

Project persistence: [Ventu DAW Project Format v1](docs/DAW_PROJECT_FORMAT_V1.md) · Reaper operation policy: [project_store.rpr](reaper-ops/project_store.rpr). The Reaper runtime conformance test is pinned in [its workflow](.github/workflows/reaper-project-store.yml). See [CONTRIBUTING.md](CONTRIBUTING.md), [SECURITY.md](SECURITY.md) and [LICENSE](LICENSE).
