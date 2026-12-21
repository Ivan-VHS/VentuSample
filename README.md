# VentuSample
<p align="center"><img src="assets/ivan-vhs-brand.svg" alt="Ivan-VHS engineering portfolio — VentuSample" width="100%"></p>

> **Product system:** [PRODUCT_SYSTEM.md](PRODUCT_SYSTEM.md)
> **Competitive readiness:** [COMPETITIVE_READINESS.md](COMPETITIVE_READINESS.md)

> **Portfolio naming:** [Ivan-VHS Product Naming Standard](https://github.com/Ivan-VHS/Reaper/blob/main/docs/PRODUCT_NAMING_STANDARD.md)

**Главный центр приложения:** [Control Center](control-center/) · [Карта системы](CONTROL_CENTER.md).


![VentuSample — Crate Chop Print](docs/uiux/hero.svg)

**Visual atlas:** [Identity Profile](docs/visual-atlas/IDENTITY.md) · [Repository Atlas (SVG)](docs/visual-atlas/atlas.svg) · [Tooling Map (SVG)](docs/visual-atlas/TOOLING.svg).


**Deterministic offline audio generation, sample processing and production workstation.**

## What VentuSample generates

## Create and shape audio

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
- Analyze peak, RMS, crest and gated integrated loudness.
- Mix up to 64 local WAV stems and run the ONE Post / Mix / Master processing chain.
- Export PCM16 WAV assets and a pack manifest.
- Monitor real file-level render progress and cancel a batch safely between WAV exports; cancelled batches remove only their own partial outputs.
- Persist versioned creative-session and preset data.

The CRATE production workflow organizes work into Crate, Chop, Pocket, Drum, Loop, Arrangement, Texture, Beat Routing, Mix and Print. See [Sample Intelligence & MPC Workbench](docs/SAMPLE_INTELLIGENCE_MPC_WORKBENCH.md) for the new native chopping and pocket workflow.

## Musical timebase and composition structure

Ventu now includes a portable C++20 musical-coordinate module with 960 ticks per quarter note, bounded variable-tempo maps, time-signature changes, named section markers and bidirectional tick/frame conversion. It supports long-form arrangement planning without forcing a composition into one BPM or one meter. Empty maps retain the existing fixed-tempo/fixed-meter fallback.

The timebase is now used by the offline project model as a shared musical-coordinate contract. The first integrated arrangement workflow aligns generator lanes by the validated BPM, bar count and sample rate, saves clip positions and MIDI events, and prints separate stems. It does not claim automatic transcription or tempo detection.

## Audio and file contracts

| Area | Current contract |
|---|---|
| Input WAV | PCM16, mono or stereo, 8–192 kHz, up to 128 MiB and 20 million frames |
| Chopping | Four slices; semitone resampling from -12 to +12 |
| Variation | Explicit or derived seeds; phrase turns every four bars |
| Timing | Shared swing, snare offset and bounded micro-humanization |
| Processing | Offline filters, saturation and linked-stereo bus compression |
| Export | PCM16 WAV plus pack manifest v2 |
| Analysis | Peak, RMS, crest and gated integrated LUFS |
| Presets | Versioned ventusample.preset.v1 JSON contract |

Integrated LUFS is reported for files at least 400 ms long. The mastering pass does not impose a loudness target or claim EBU R128 programme compliance. Procedural profiles are original parameter patterns, not artist or recording emulations.

## Included starter profiles

| Preset | Starting profile |
|---|---|
| east-coast-pocket-93.json | 93 BPM, 58% swing |
| boom-bap-crate-88.json | 88 BPM, 62% swing |
| g-unit-knock-93.json | 93 BPM, 56% swing |
| golden-era-chop-90.json | 90 BPM, 60% swing |

Presets contain parameter recipes. They do not include audio files or third-party samples.

## Architecture

~~~text
seed + profile + bounded parameters
                 |
                 v
        generator and session model
                 |
                 v
       C11 DSP primitives + C++20 core
                 |
           offline rendering
                 |
          +------+------+
          v             v
       analysis    effects routing
          +------+------+
                 v
          PCM16 WAV + manifest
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

## Build the portable core

This configuration does not require Qt:

~~~sh
cmake -S . -B build-core -DCMAKE_BUILD_TYPE=Release -DVENTU_BUILD_DESKTOP=OFF -DVENTU_BUILD_TESTS=ON
cmake --build build-core --parallel
ctest --test-dir build-core --output-on-failure
~~~

## Build the Qt workstation

~~~sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DVENTU_BUILD_DESKTOP=ON -DVENTU_BUILD_TESTS=ON
cmake --build build --parallel 2
ctest --test-dir build --output-on-failure
~~~

### Build the portable core without Qt

~~~sh
cmake -S . -B build-core -DCMAKE_BUILD_TYPE=Release -DVENTU_BUILD_DESKTOP=OFF -DVENTU_BUILD_TESTS=ON
cmake --build build-core --parallel
ctest --test-dir build-core --output-on-failure
~~~

The desktop target is registered when Qt 6 Widgets is available. Without Qt, use the portable core build.

## What the current workflow does not claim

## Folder Command Deck

See [COMMAND_DECK.md](COMMAND_DECK.md) for the app-specific Capability Index, Context Workbench and Live State / Schema / Execution Log contract. The deck preserves the current implementation and adapter boundaries.

## Documentation

- [VentuSample Lobster Noir visual theme v1](docs/VENTUSAMPLE_LOBSTER_NOIR_THEME_V1.md)
- [Cinematic arrangement and musical timebase v1](docs/CINEMATIC_ARRANGEMENT_V1.md)
- [Cancellable Render Sessions v1](docs/CANCELLABLE_RENDER_SESSIONS_V1.md) — truthful progress, cooperative cancellation and partial-pack cleanup.
- [Architecture and audio contract](docs/ARCHITECTURE.md)
- [Feature matrix](docs/FEATURES.md)
- [CRATE production suite](docs/CRATE_PRODUCTION_SUITE.md)
- [Creative Session v1](docs/VENTUSAMPLE_CREATIVE_SESSION_V1.md)
- [DSP, MIDI and resampling](docs/MIDI_AND_RESAMPLING.md)
- [Procedural Instrument Engine v1](docs/PROCEDURAL_INSTRUMENT_ENGINE_V1.md)
- [Preset collection](examples/hip-hop-presets/README.md)
- [Documentation index](docs/README.md)
- [Unified documentation standard](docs/UNIFIED_DOCUMENTATION_STANDARD.md)
- [Documentation control](docs/DOCUMENTATION_CONTROL.md)
- [Contributing](CONTRIBUTING.md)

VentuSample is distributed under [Apache-2.0](LICENSE).

## Commercial 66 visual system

This repository uses the shared [COMMERCIAL 66 palette](design-system/COMMERCIAL_66_COLOR_SYSTEM_V1.md) with [machine-readable tokens](design-system/commercial-66.json). Visual balance target: **60% neutral surfaces / 25% structural contrast / 10% primary accent / 5% supporting and status accents**. VentuSample identity accent: **Action Orange** (`#E96B2C`). Audio waveforms, spectra and user-produced audio visualizations retain their data semantics.
## New contributor resources

- [Getting started](GETTING_STARTED.md) — build, run, and verify the first supported workflow.
- [FAQ](FAQ.md) — answers to common beginner questions and project boundaries.


## Offline multitrack projects

The local arrangement layer composes independent Drums, Bass and Melody generator lanes, supports additional mono/stereo audio lanes, and renders per-track WAV stems plus a stereo master and Standard MIDI File type 1. A portable .vsp package stores the generator recipe, track mixer state, clip positions, source clips and MIDI note events. Project creation, rendering, save/load and stem export do not require a network connection, cloud model, account or paid credits. See docs/OFFLINE_MULTITRACK_PROJECTS_V1.md.

## Trill Drill Will

[Trill Drill Will Framework v1](docs/TRILL_DRILL_WILL_FRAMEWORK_V1.md) adds deterministic Trill, Drill and Hybrid phrase event maps with a section-based arrangement arc. It is an independent C++20 planner, not a PCM renderer or real-time audio callback.
