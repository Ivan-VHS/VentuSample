# VentuSample — multitrack DAW and deterministic sample workstation

> Portfolio map: [Ivan-VHS project portfolio](https://github.com/Ivan-VHS/Reaper/blob/main/docs/IVAN_VHS_PORTFOLIO_INDEX.md).

> **Shared experience system:** [IVHS Modern Editorial 2027](https://github.com/Ivan-VHS/Reaper/blob/main/docs/IVHS_MODERN_EDITORIAL_2027.md).

VentuSample is a desktop audio workstation for arranging, recording, mixing and mastering audio, alongside its deterministic sample generator. Its portable engine combines C11 DSP components with a C++20 multitrack graph. The Qt 6 desktop application uses Qt Multimedia for explicit audio-device input/output; native VST3 effect hosting is optional and uses the official Steinberg SDK.

> **Portfolio naming:** [Ivan-VHS Product Naming Standard](https://github.com/Ivan-VHS/Reaper/blob/main/docs/PRODUCT_NAMING_STANDARD.md)

## Ventu DAW v1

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

## Smart generation and quality autopilot

The optional **SMART GENERATION · QUALITY AUTOPILOT** block tests up to 12 deterministic parameter candidates before the normal pack export. It ranks the candidates using the existing Sample Quality Gate plus a transparent Balanced, Punch, Warm or Wide intent fit. The selected parameters are reused for the pack render, and the chosen candidate plus both scores are recorded in the session log.

This is a bounded, local heuristic search—not a trained neural network. It leaves the source sample and preset files unchanged. See [Generation Intelligence & Quality Autopilot](docs/GENERATION_INTELLIGENCE.md) for limits, scoring and API details.

## What the generator produces

The generator turns repeatable configurations into local audio files and versioned pack metadata. Under the same supported implementation, inputs and seed are intended to reproduce the same generated result.

![VENTUSAMPLE — visual concept board](docs/uiux/concept-board.svg)

> **Visual concept:** [Open board](docs/uiux/concept-board.svg) · [Refresh specification](docs/uiux/CONCEPT_REFRESH_2026.md) — concept reference, not a live build screenshot.

**Visual atlas:** [Identity Profile](docs/visual-atlas/IDENTITY.md) · [Repository Atlas (SVG)](docs/visual-atlas/atlas.svg) · [Tooling Map (SVG)](docs/visual-atlas/TOOLING.svg).


**Deterministic offline audio generation, sample processing and production workstation.**

## Ventu DAW v1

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

The offline media-preservation utility exposes one `preserve_media()` workflow for content-addressed copying, atomic manifest writing and optional fixity verification; source roots are protected from output writes. See [Unified media preservation workflow](docs/UNIFIED_MEDIA_PRESERVATION.md).

## Desktop build and release

[**Windows x64 release workflow**](.github/workflows/release.yml) · [GitHub Releases](https://github.com/Ivan-VHS/VentuSample/releases)

The manual workflow `.github/workflows/release.yml` requires an exact `vX.Y.Z` tag and explicit release confirmation. It builds and verifies `VentuSample-windows-x64.zip` with `SHA256SUMS.txt`, then creates a draft GitHub Release for human review and publication. As of 2026-12-09, the published Releases page contains only a source-only preview; no Windows application package has been published. Build locally with the Qt 6 instructions below.

**Requirements:** CMake 3.21+, a C++20 compiler and a C compiler for the C11 DSP layer. Qt 6 Widgets is optional. Ninja is recommended on Linux.

## Production workflow

A generation session combines a seed, a style profile and bounded parameters. The engine renders local audio buffers and exports audio files with versioned metadata.

- Generate melody, drum, bass and phrase-level variations.
- Render Composition Rework passages in 4, 8 or 16 bars with evolving sections, coordinated harmony, lead motif, bass, drums, texture, optional source rearrangement and separate WAV stems.
- Import bounded PCM16 WAV material and split a source into four slices.
- Resample slices by semitone with explicit pitch/speed coupling.
- Analyze a selected WAV as a Music DNA reference (candidate tempo/confidence, transient density, low/mid/high balance and stereo width), then blend timing and density guidance into the current generation profile.
- Rebuild imported sources on deterministic 4/8/16/32-cut-per-bar MPC grids; the legacy four-cut mode remains the default.
- Apply offline filters, saturation, compression and seeded effects routing.
- Analyze sample peak, interpolated true peak, RMS, crest, integrated LUFS and stereo balance; export 24-bit PCM WAV packs by default, with PCM16 compatibility and Float32 archival export.
- Save generator presets and creative-session data for repeatable production passes.

## Audio and file contracts

| Area | Current contract |
|---|---|
| Generator source WAV | PCM16 / PCM24 / IEEE Float32, mono or stereo, 8–192 kHz, up to 128 MiB and 20 million frames |
| DAW source clips | Bounded PCM16 WAV through the existing loader; session clips currently share the project sample rate |
| Chopping | Four slices with semitone resampling from -12 to +12 |
| Variation | Explicit or derived seeds; phrase turns every four bars |
| Timing | Shared drum/melody swing, snare offset and bounded micro-humanization |
| Processing | Offline generator DSP; DAW track/bus insert graph, gain/pan/mute/solo and automation model |
| Export | 48 kHz / 24-bit PCM generator packs + manifest v3 by default; PCM16 compatibility, Float32 archive, deterministic TPDF and 8× linked true-peak limiting |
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
seed + bounded parameters -> deterministic renderer -> offline DSP -> WAV + manifest

DAW:
WAV clips + takes -> track graph -> buses / sends / inserts -> master -> device output
                                                       -> offline bounce -> mastering -> PCM16 WAV
~~~

The portable C++20 DAW graph stays independent of Qt. The desktop application owns the Qt Multimedia device adapter and the user interface. The VST3 host remains an explicit optional target; it is not a hidden dependency and the Steinberg SDK is not downloaded automatically.

## Requirements

- CMake 3.21 or newer.
- C11 and C++20 compilers.
- Qt 6 Widgets and Qt 6 Multimedia for the desktop DAW tab.
- The official Steinberg VST3 SDK only when building the optional native host.

## Build the portable core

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

When Qt Multimedia is unavailable, the portable engine can still be built, but the DAW tab is omitted from the desktop target.

## Optional VST3 host

The VST3 effect host requires a locally installed official SDK:

~~~sh
cmake -S . -B build-vst3 \
  -DVENTU_BUILD_DESKTOP=ON \
  -DVENTU_BUILD_VST3_HOST=ON \
  -DVENTU_VST3_SDK_ROOT=/path/to/VST3_SDK
cmake --build build-vst3 --parallel 2
~~~

Current VST3 adapter scope: audio-effect classes, one main mono/stereo audio bus, Float32 processing and normalized parameter updates. It does not yet host instruments, MIDI events, sidechain/multi-bus layouts, vendor editor windows or persistent plug-in state. Plug-ins are native executable code and must be trusted.

## Optional VST3 host

The VST3 effect host requires a locally installed official SDK:

~~~sh
cmake -S . -B build-vst3 \
  -DVENTU_BUILD_DESKTOP=ON \
  -DVENTU_BUILD_VST3_HOST=ON \
  -DVENTU_VST3_SDK_ROOT=/path/to/VST3_SDK
cmake --build build-vst3 --parallel 2
~~~

Current VST3 adapter scope: audio-effect classes, one main mono/stereo audio bus, Float32 processing and normalized parameter updates. It does not yet host instruments, MIDI events, sidechain/multi-bus layouts, vendor editor windows or persistent plug-in state. Plug-ins are native executable code and must be trusted.

~~~sh
cmake -S . -B build-core -DCMAKE_BUILD_TYPE=Release -DVENTU_BUILD_DESKTOP=OFF -DVENTU_BUILD_TESTS=ON
cmake --build build-core --parallel
ctest --test-dir build-core --output-on-failure
~~~

| Option | Default | Purpose |
|---|---:|---|
| VENTU_BUILD_DESKTOP | ON | Build the Qt desktop workstation when Qt 6 is available |
| VENTU_BUILD_TESTS | ON | Build deterministic generator and contract tests |
| VENTU_ENABLE_SANITIZERS | OFF | Enable AddressSanitizer and UndefinedBehaviorSanitizer with GCC/Clang |
| VENTU_BUILD_VST3_HOST | OFF | Enable optional native VST3 effect hosting with the official local SDK |
| VENTU_VST3_SDK_ROOT | Empty | Explicit local Steinberg VST3 SDK directory |
| REAPER_SOURCE_DIR | Empty | Optional explicit local Reaper source checkout for native expression integration |

## What the current workflow does not claim

## Folder Command Deck

See [COMMAND_DECK.md](COMMAND_DECK.md) for the app-specific Capability Index, Context Workbench and Live State / Schema / Execution Log contract. The deck preserves the current implementation and adapter boundaries.

## Documentation

- [DAW engine and desktop v1](docs/DAW_ENGINE_V1.md)
- [VST3 host contract](docs/VST3_PLATFORM_V1.md)
- [Feature matrix](docs/FEATURES.md)
- [Architecture and audio contract](docs/ARCHITECTURE.md)
- [Feature matrix](docs/FEATURES.md)
- [CRATE production suite](docs/CRATE_PRODUCTION_SUITE.md)
- [Creative Session v1](docs/VENTUSAMPLE_CREATIVE_SESSION_V1.md)
- [DSP, MIDI and resampling](docs/MIDI_AND_RESAMPLING.md)
- [Game and OS audio packs](docs/GAME_AUDIO_PACKS.md)
- [Generation provider policy — local only](docs/GENERATION_PROVIDER_POLICY.md)
- [Preset collection](examples/hip-hop-presets/README.md)
- [Documentation index](docs/README.md)
- [Unified documentation standard](docs/UNIFIED_DOCUMENTATION_STANDARD.md)
- [Documentation control](docs/DOCUMENTATION_CONTROL.md)
- [Contributing](CONTRIBUTING.md)

VentuSample is distributed under [Apache-2.0](LICENSE).

Read CONTRIBUTING.md before changing generation, DSP behavior, preset schemas or pack formats. VentuSample is distributed under Apache-2.0 (LICENSE).


## Product core audit

The selected main-application modules, observed implementation status, source paths and productization gates are recorded in [PRODUCT_CORE_AUDIT_V1.json](product-core/PRODUCT_CORE_AUDIT_V1.json). The manifest is an audited selection and integration contract; its status labels do not claim runtime or release verification.
