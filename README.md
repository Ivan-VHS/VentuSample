# VentuSample

> **Product system:** [PRODUCT_SYSTEM.md](PRODUCT_SYSTEM.md)

**Главный центр приложения:** [Control Center](control-center/) · [Карта системы](CONTROL_CENTER.md).


![VentuSample unified UI/UX hero](docs/uiux/hero.svg)

**Unified UI/UX 2026:** shared components, accessibility and motion contract; [50-pattern product UX specification](docs/UTKA_UNIFIED_UI_UX_2026.md) (design inventory, not an implementation-status claim).


**Deterministic offline audio generation, sample processing and production workstation.**

VentuSample creates repeatable loops, chops, beats and production assets from explicit seeds, style profiles and bounded parameters. The portable engine combines C11 DSP components with a C++20 core. When Qt 6 is available, the repository also builds a native desktop workstation.

[![CI](https://github.com/Ivan-VHS/VentuSample/actions/workflows/ci.yml/badge.svg?branch=main)](https://github.com/Ivan-VHS/VentuSample/actions/workflows/ci.yml)
[![Quality and repeatability](https://github.com/Ivan-VHS/VentuSample/actions/workflows/quality-repeatability-native.yml/badge.svg?branch=main)](https://github.com/Ivan-VHS/VentuSample/actions/workflows/quality-repeatability-native.yml)
[![CodeQL](https://github.com/Ivan-VHS/VentuSample/actions/workflows/codeql.yml/badge.svg?branch=main)](https://github.com/Ivan-VHS/VentuSample/actions/workflows/codeql.yml)

## Desktop application

[**VentuSample desktop releases and downloads**](https://github.com/Ivan-VHS/VentuSample/releases)

The Windows x64 package is built by `.github/workflows/release.yml` from an exact `vX.Y.Z` tag after explicit release confirmation. The workflow creates a draft release containing VentuSample-windows-x64.zip and SHA256SUMS.txt; review and publish that draft before treating it as a public download. Build locally with the Qt 6 instructions below.


## Production workflow

A generation session combines a seed, a style profile and bounded parameters. The engine renders local audio buffers and exports audio files with versioned metadata.

- Generate melody, drum, bass and phrase-level variations.
- Import bounded PCM16 WAV material and split a source into four slices.
- Resample slices by semitone with explicit pitch/speed coupling.
- Apply offline filters, saturation, compression and seeded effects routing.
- Analyze peak, RMS, crest and gated integrated loudness.
- Export PCM16 WAV assets and a pack manifest.
- Persist versioned creative-session and preset data.

The CRATE production workflow organizes work into Crate, Chop, Pocket, Drum, Loop, Arrangement, Texture, Beat Routing, Mix and Print.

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

The Qt 6 workstation exposes offline generation, source-sample controls, MIDI export, preset slots, audio-suite dialogs, stochastic routing, plug-in management, output files and generation diagnostics.

The current audio contract remains offline rendering. Multitrack project packages, clip media, track mixer controls, MIDI arrangement export, WAV stems and master printing are local and do not require a cloud service. This README does not claim a real-time DAW engine, live recording path, VST/AU host or hardware audio driver.

## Requirements

- CMake 3.21 or newer.
- C11 and C++20 compilers.
- Git.
- Qt 6 Widgets for the optional desktop target.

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

If Qt 6 Widgets is unavailable, CMake can still configure the portable core, but it will not produce the desktop executable.

## CMake options

| Option | Default | Purpose |
|---|---:|---|
| VENTU_BUILD_DESKTOP | ON | Build the Qt workstation when Qt 6 is available |
| VENTU_BUILD_TESTS | ON | Configure generator and contract tests |
| VENTU_ENABLE_SANITIZERS | OFF | Enable ASan and UBSan with GCC/Clang |
| REAPER_SOURCE_DIR | Empty | Explicit local Reaper checkout for optional expression integration |

The optional Reaper integration uses a caller-supplied local source tree. The build does not fetch peer repositories automatically.

## Documentation

- [VentuSample Lobster Noir visual theme v1](docs/VENTUSAMPLE_LOBSTER_NOIR_THEME_V1.md)
- [Cinematic arrangement and musical timebase v1](docs/CINEMATIC_ARRANGEMENT_V1.md)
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

VentuSample is distributed under [Apache-2.0](LICENSE).

## Shared visual system

This repository follows the [IVHS Triad 22 color system](design-system/IVHS_COLOR_SYSTEM_V1.md). Validate the canonical 22-color token contract with `python design-system/validate_palette.py`.

The Qt workstation uses its product-owned [Lobster Noir theme](docs/VENTUSAMPLE_LOBSTER_NOIR_THEME_V1.md): coffee-black surfaces, coral actions, bordeaux selection states and graphite borders. Audio measurements and rendered signal data retain their domain-specific colors.


## New contributor resources

- [Getting started](GETTING_STARTED.md) — build, run, and verify the first supported workflow.
- [FAQ](FAQ.md) — answers to common beginner questions and project boundaries.


## Offline multitrack projects

The local arrangement layer composes independent Drums, Bass and Melody generator lanes, supports additional mono/stereo audio lanes, and renders per-track WAV stems plus a stereo master and Standard MIDI File type 1. A portable .vsp package stores the generator recipe, track mixer state, clip positions, source clips and MIDI note events. Project creation, rendering, save/load and stem export do not require a network connection, cloud model, account or paid credits. See docs/OFFLINE_MULTITRACK_PROJECTS_V1.md.
