# VentuSample — deterministic offline audio sample generator

VentuSample is an offline audio sample generator and DSP workstation for creating repeatable loops, chops, beats and production assets from explicit seeds, style profiles and bounded parameters. Its portable engine combines C11 DSP components with a C++20 audio core; the optional Qt 6 desktop application provides a user-facing workstation.

[![CI](https://github.com/Ivan-VHS/VentuSample/actions/workflows/ci.yml/badge.svg?branch=main)](https://github.com/Ivan-VHS/VentuSample/actions/workflows/ci.yml)
[![Quality and repeatability](https://github.com/Ivan-VHS/VentuSample/actions/workflows/quality-repeatability-native.yml/badge.svg?branch=main)](https://github.com/Ivan-VHS/VentuSample/actions/workflows/quality-repeatability-native.yml)
[![CodeQL](https://github.com/Ivan-VHS/VentuSample/actions/workflows/codeql.yml/badge.svg?branch=main)](https://github.com/Ivan-VHS/VentuSample/actions/workflows/codeql.yml)

## What VentuSample generates

VentuSample turns a repeatable configuration into local audio files and versioned pack metadata. The same supported inputs and seed are intended to reproduce the same generated result under the same implementation.

- Build loops from melody, drums, bass and phrase-level variation.
- Import bounded PCM16 WAV sources and split them into four slices.
- Resample slices by semitone with explicit pitch/speed coupling.
- Apply offline filters, saturation, compression and seeded effects routing.
- Analyze output levels and export PCM16 WAV assets with a manifest.
- Save creative-session and preset data for repeatable production passes.

## Audio and file contracts

| Area | Current contract |
|---|---|
| Source WAV | PCM16, mono or stereo, 8–192 kHz, up to 128 MiB and 20 million frames |
| Chopping | Four slices with semitone resampling from -12 to +12 |
| Variation | Explicit or derived seeds; phrase turns every four bars |
| Timing | Shared drum/melody swing, snare offset and bounded micro-humanization |
| Processing | Offline filters, saturation and linked-stereo bus compression |
| Export | PCM16 WAV plus pack manifest v2 |
| Analysis | Peak, RMS, crest and gated integrated LUFS; mastering report also records interpolated true peak and limiter reduction |
| Presets | Versioned `ventusample.preset.v1` JSON contract |

Integrated LUFS is reported for files at least 400 ms long. The optional mastering pass does not impose an LUFS target or claim EBU R128 programme compliance. Procedural profiles are original patterns; a preset is not an artist or recording emulation.

## CRATE production workflow

The CRATE workflow separates production into focused rooms: Crate, Chop, Pocket, Drum, Loop, Arrangement, Texture, Beat Routing, Mix and Print. Four starter presets are included:

| Preset file | Starting profile |
|---|---|
| `east-coast-pocket-93.json` | 93 BPM, 58% swing |
| `boom-bap-crate-88.json` | 88 BPM, 62% swing |
| `g-unit-knock-93.json` | 93 BPM, 56% swing |
| `golden-era-chop-90.json` | 90 BPM, 60% swing |

Load a preset through the VentuSample desktop workstation and select your own source WAV. Presets contain parameter recipes, not audio files or third-party samples.

## Architecture and processing model

```text
Seed + profile + bounded parameters
                 │
                 ▼
        deterministic generator
                 │
                 ▼
       C11 DSP primitives + C++20 core
                 │
          offline processing
                 │
       ┌─────────┴─────────┐
       ▼                   ▼
   analysis            effects routing
       └─────────┬─────────┘
                 ▼
        PCM16 WAV + manifest
```

The repository now also contains a separate native DAW graph foundation: multitrack project structures, audio clips and takes, transport, mixer buses/sends, gain/pan automation, track arming and bounded input capture. The current Qt desktop is still the generator workstation; the graph is a standalone C++20 library and is not yet wired to live audio devices or a DAW timeline UI. Offline DAW bounces can use Ventu’s existing linked true-peak mastering processor and PCM16 WAV export. The graph now supports real-time stereo insert-processor chains on tracks and the master bus, with reported latency/tail. VST3-specific loading/processing, MIDI instruments and automatic plug-in delay compensation remain unimplemented. No background audio capture or implicit device control is performed.

## Desktop workstation

The Qt 6 workstation exposes offline generation, source-sample controls, MIDI export, preset slots, audio-suite dialogs, stochastic routing, plug-in management, output files and generation diagnostics. The Windows capture workflow writes `assets/screenshots/ventusample-studio.png` after the native target builds and a visible application window starts.

## Requirements

- CMake 3.21 or newer.
- C11 and C++20 compilers.
- Git.
- Qt 6 Widgets for the optional desktop application.

## Build and test the portable core

This configuration does not require Qt:

```sh
cmake -S . -B build-core -DCMAKE_BUILD_TYPE=Release -DVENTU_BUILD_DESKTOP=OFF -DVENTU_BUILD_TESTS=ON
cmake --build build-core --parallel
ctest --test-dir build-core --output-on-failure
```

## Build and test the Qt desktop workstation

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DVENTU_BUILD_DESKTOP=ON -DVENTU_BUILD_TESTS=ON
cmake --build build --parallel 2
ctest --test-dir build --output-on-failure
```

The desktop target is built when Qt 6 is available. Core libraries and offline DSP contracts remain separate from the Qt application layer.

## CMake configuration

| Option | Default | Purpose |
|---|---:|---|
| `VENTU_BUILD_DESKTOP` | `ON` | Build the Qt desktop workstation when Qt 6 is available |
| `VENTU_BUILD_TESTS` | `ON` | Build deterministic generator and contract tests |
| `VENTU_ENABLE_SANITIZERS` | `OFF` | Enable AddressSanitizer and UndefinedBehaviorSanitizer with GCC/Clang |
| `REAPER_SOURCE_DIR` | Empty | Optional explicit local Reaper source checkout for native expression integration |

The optional Reaper integration uses a local source path supplied by the caller. The build does not fetch a peer repository automatically.

## Documentation

- [DAW engine foundation v1](docs/DAW_ENGINE_V1.md)
- [Feature matrix](docs/FEATURES.md)
- [Architecture and audio contract](docs/ARCHITECTURE.md)
- [CRATE production suite](docs/CRATE_PRODUCTION_SUITE.md)
- [Creative Session v1](docs/VENTUSAMPLE_CREATIVE_SESSION_V1.md)
- [Hip-hop preset crate](examples/hip-hop-presets/README.md)
- [DSP and resampling](docs/MIDI_AND_RESAMPLING.md)
- [Documentation index](docs/README.md)

## Contributing and license

Read [CONTRIBUTING.md](CONTRIBUTING.md) before changing generation, DSP behavior, preset schemas or pack formats. VentuSample is distributed under [Apache-2.0](LICENSE).
