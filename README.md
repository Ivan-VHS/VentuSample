# VentuSample: Native Hip-Hop Sample and Music Workstation

> **Product system:** [PRODUCT_SYSTEM.md](PRODUCT_SYSTEM.md)
> **Competitive readiness:** [COMPETITIVE_READINESS.md](COMPETITIVE_READINESS.md)

**IVAN-VHS / IMPERIAL NOIR & GLASS.** This repository is part of an evidence-led engineering portfolio. The shared parent layer unifies contrast, typography and a restrained gold signal; the product's own identity, technical scope and maturity remain authoritative. [Portfolio brand standard](https://github.com/Ivan-VHS/Reaper/blob/main/docs/IVAN_VHS_PORTFOLIO_BRAND_STANDARD_V1.md).


<p align="center"><strong>Deterministic sample creation and multitrack audio production.</strong></p>
<!-- README_LANGUAGE_SWITCHER -->
<p align="center">[English](README.md) · [简体中文](README.zh-CN.md) · [Русский](README.ru.md) · [Українська](README.uk.md)</p>
<!-- /README_LANGUAGE_SWITCHER -->

- **Engine:** [src/](src/) · [engines/](engines/) · [native/](native/) · [native-autofill/](native-autofill/)
- **Workstation:** [studio/](studio/) · [ui/](ui/) · [control-center/](control-center/) · [mobile/](mobile/) · [mini-apps/](mini-apps/)
- **Audio resources:** [assets/](assets/) · [presets/](presets/) · [config/](config/) · [vocabulary/](vocabulary/) · [data/](data/)
- **Contracts + QA:** [schemas/](schemas/) · [integrations/](integrations/) · [tests/](tests/) · [examples/](examples/)
- **Docs + design:** [docs/](docs/) · [design-system/](design-system/) · [site/](site/)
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

V1 is a real, limited DAW foundation, not a claim of feature parity with established workstations. The current desktop UI does not yet provide project save/load and crash recovery, undo/redo, waveform rendering/editing, clip drag/trim/fades, grid/snap, loop/punch regions, MIDI playback/recording/instruments, a piano roll, send/automation lane editors, native VST3 editor embedding, plug-in state persistence, automatic plug-in delay compensation, sidechain/multi-bus plug-in layouts or high-quality sample-rate conversion.

DAW imports currently use the existing bounded PCM16 WAV loader and clips in one session must share a sample rate. The audio-device adapter preallocates fixed blocks and keeps file/UI work out of its QIODevice methods, but Qt and OS audio backends are not represented as hard-real-time certified. Plug-ins execute native code in-process; load only trusted modules.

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

**Requirements:** CMake 3.21+, a C++20 compiler and a C compiler for the C11 DSP layer. Qt 6 Widgets is optional. Ninja is recommended on Linux.

The offline media-preservation utility exposes one `preserve_media()` workflow for content-addressed copying, atomic manifest writing and optional fixity verification; source roots are protected from output writes. See [Unified media preservation workflow](docs/UNIFIED_MEDIA_PRESERVATION.md).


## Repository handbook

Russian-language guide: [start](docs/handbook/index.md) · [learning path](docs/handbook/LEARNING_PATH.md) · [architecture](docs/handbook/ARCHITECTURE_MAP.md) · [verification](docs/handbook/QUALITY_AND_COMPLETION.md).

## Desktop application

[**VentuSample desktop releases and downloads**](https://github.com/Ivan-VHS/VentuSample/releases)

The Windows x64 package is built by `.github/workflows/release.yml` from an exact `vX.Y.Z` tag after explicit release confirmation. The workflow creates a draft release containing VentuSample-windows-x64.zip and SHA256SUMS.txt; review and publish that draft before treating it as a public download. Build locally with the Qt 6 instructions below.


## Production workflow

A generation session combines a seed, a style profile and bounded parameters. The engine renders local audio buffers and exports audio files with versioned metadata.

- Generate melody, drum, bass and phrase-level variations.
- Render Composition Rework passages in 4, 8 or 16 bars with evolving sections, coordinated harmony, lead motif, bass, drums, texture, optional source rearrangement and separate WAV stems.
- Import bounded PCM16 / PCM24 / Float32 WAV material and split sources into 4–32 slices with deterministic band-limited sinc resampling.
- Resample slices by semitone with explicit pitch/speed coupling.
- Analyze a selected WAV as a Music DNA reference (candidate tempo/confidence, transient density, low/mid/high balance and stereo width), then blend timing and density guidance into the current generation profile.
- Rebuild imported sources on deterministic 4/8/16/32-cut-per-bar MPC grids; the legacy four-cut mode remains the default.
- Apply offline filters, saturation, compression and seeded effects routing.
- Analyze peak, RMS, crest and gated integrated loudness.
- Export PCM16 WAV assets and a pack manifest.
- Monitor real file-level render progress and cancel a batch safely between WAV exports; cancelled batches remove only their own partial outputs.
- Persist versioned creative-session and preset data.

The CRATE production workflow organizes work into Crate, Chop, Pocket, Drum, Loop, Arrangement, Texture, Beat Routing, Mix and Print.

## Musical timebase and composition structure

Ventu now includes a portable C++20 musical-coordinate module with 960 ticks per quarter note, bounded variable-tempo maps, time-signature changes, named section markers and bidirectional tick/frame conversion. It supports long-form arrangement planning without forcing a composition into one BPM or one meter. Empty maps retain the existing fixed-tempo/fixed-meter fallback.

This is a reusable timing contract, not a claim that the current desktop exposes a full arrangement editor, automatic transcription or tempo detection. The existing offline renderer and frame-based audio paths retain their current behavior until a separately tested integration connects them to this timebase.

## Audio and file contracts

| Area | Current contract |
|---|---|
| Generator source WAV | PCM16 / PCM24 / Float32, mono or stereo, 8–192 kHz, up to 128 MiB and 20 million frames |
| DAW source clips | Bounded PCM16 WAV through the existing loader; session clips currently share the project sample rate |
| Chopping | 4/8/16/32 slices per bar, band-limited sinc sample-rate/pitch resampling from -12 to +12 semitones |
| Variation | Explicit or derived seeds; phrase turns every four bars |
| Timing | Shared drum/melody swing, snare offset and bounded micro-humanization |
| Processing | Offline generator DSP; DAW track/bus insert graph, gain/pan/mute/solo and automation model |
| Export | PCM24-by-default generator packs (PCM16/PCM24/Float32) + manifest v2; DAW offline master print |
| Analysis | Peak, RMS, crest and gated integrated LUFS; offline mastering report records interpolated true peak and limiter reduction |
| Presets | Versioned ventusample.preset.v1 JSON contract |

Integrated LUFS is reported for generator outputs at least 400 ms long. The offline DAW master-print path uses linked true-peak limiting; it does not yet expose a configurable programme-loudness target workflow or claim EBU R128 programme compliance. Procedural profiles are original patterns; a preset is not an artist or recording emulation.

## Included starter profiles

The CRATE workflow separates sample creation into focused rooms: Crate, Chop, Pocket, Drum, Loop, Arrangement, Texture, Beat Routing, Mix and Print. Four starter presets are included:

| Preset file | Starting profile |
|---|---|
| east-coast-pocket-93.json | 93 BPM, 58% swing |
| boom-bap-crate-88.json | 88 BPM, 62% swing |
| g-unit-knock-93.json | 93 BPM, 56% swing |
| golden-era-chop-90.json | 90 BPM, 60% swing |

Presets contain parameter recipes, not audio files or third-party samples.

## Architecture

~~~text
Generator:
seed + bounded parameters -> deterministic renderer -> band-limited source resampling -> offline DSP -> PCM16/24/Float32 WAV + versioned manifest

DAW:
WAV clips + takes -> track graph -> buses / sends / inserts -> master -> device output
                                                       -> offline bounce -> mastering -> PCM16 WAV
~~~

## Current application boundary

The Qt 6 workstation exposes offline generation, source-sample controls, MIDI export, preset slots, audio-suite dialogs, stochastic routing, plug-in management, output files and generation diagnostics. Its local Playback Deck adds a bounded queue, play/pause/stop/previous/next, seeking, volume, mute, playback speed, output-device selection, shuffle/repeat, local M3U playlists, drag-and-drop and a PCM16 WAV waveform preview. Generated WAVs can be auditioned from the player without leaving VentuSample.

Offline generation and rendering remain deterministic and independent from playback. The Playback Deck is a local-file listening surface backed by Qt Multimedia's system output; codec availability follows the installed platform backend, and waveform preview is limited to WAV files accepted by the bounded PCM16 reader. It is not a real-time DSP callback, live recorder, multitrack DAW transport, VST/AU host, cloud streamer or hardware audio driver.

## Requirements

- CMake 3.21 or newer.
- C11 and C++20 compilers.
- Git.
- Qt 6 Widgets for the optional desktop target.
- Qt 6 Multimedia to enable local Playback Deck playback; the portable core and remaining desktop UI stay buildable without it.

The CMake project can keep the native core buildable when the optional .NET SDK is unavailable. Neural model weights are not bundled; the music engine uses its documented procedural backend.

The portable engine and all enabled contract tests share the `portable-release` preset; Qt is not required:

~~~sh
cmake --preset portable-release
cmake --build --preset portable-release --parallel 2
ctest --preset portable-release
~~~

## Build the Qt workstation

With Qt 6 Widgets installed, use the same preset-driven configure/build/test flow:

~~~sh
cmake --preset desktop-release
cmake --build --preset desktop-release --parallel 2
ctest --preset desktop-release
~~~

The desktop target is enabled when a compatible Qt 6 installation is available. CMake reports when the optional .NET music engine is skipped.

## Project scope

**Explore:** [Architecture](docs/) · [Visual atlas](docs/visual-atlas/IDENTITY.md) · [Releases](https://github.com/Ivan-VHS/VentuSample/releases) · [License](LICENSE)
## Repository Atlas

A generated map of the product surfaces, module roots, architecture registries, entry points, tests and CI delivery paths.

Run `python tools/repository_atlas.py` to create `ATLAS.html` (interactive dashboard) and `ATLAS.md` (GitHub-renderable map). Run `python tools/repository_atlas.py --check` to validate discovered architecture JSON files.

- [VentuSample Lobster Noir visual theme v1](docs/VENTUSAMPLE_LOBSTER_NOIR_THEME_V1.md)
- [Cinematic arrangement and musical timebase v1](docs/CINEMATIC_ARRANGEMENT_V1.md)
- [Cancellable Render Sessions v1](docs/CANCELLABLE_RENDER_SESSIONS_V1.md) — truthful progress, cooperative cancellation and partial-pack cleanup.
- [Architecture and audio contract](docs/ARCHITECTURE.md)
- [Feature matrix](docs/FEATURES.md)
- [CRATE production suite](docs/CRATE_PRODUCTION_SUITE.md)
- [Creative Session v1](docs/VENTUSAMPLE_CREATIVE_SESSION_V1.md)
- [DSP, MIDI and resampling](docs/MIDI_AND_RESAMPLING.md)
- [Preset collection](examples/hip-hop-presets/README.md)
- [Documentation index](docs/README.md)
- [Unified documentation standard](docs/UNIFIED_DOCUMENTATION_STANDARD.md)
- [Documentation control](docs/DOCUMENTATION_CONTROL.md)
- [Contributing](CONTRIBUTING.md)

## Visual help and quick reference

Open the [Visual Help Atlas](VISUAL_HELP_ATLAS.md) for a compact project overview, the relevant visual reference or screenshot, a workflow diagram, first steps, and troubleshooting links.


## Product growth and search visibility

- [Getting started](GETTING_STARTED.md) — build, run, and verify the first supported workflow.
- [FAQ](FAQ.md) — answers to common beginner questions and project boundaries.

## Human Agency

[Human Agency implementation and verification](docs/HUMAN_AGENCY_V1.md)
