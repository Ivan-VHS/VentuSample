# 🎛️ VentuSample — Procedural Audio Workstation

**A native procedural sample workstation built around a C++20/Qt 6 desktop application and an offline audio-processing core.**

<p align="center">
  <img src="assets/readme/dashboard.svg" alt="VentuSample processing pipeline and capability overview" width="100%">
</p>

<p align="center">
  <a href="assets/screenshots/ventusample-studio.png">
    <img src="assets/screenshots/ventusample-studio.png" alt="VentuSample desktop application" width="100%">
  </a>
</p>

  [![CI](https://img.shields.io/github/actions/workflow/status/Ivan-VHS/VentuSample/ci.yml?branch=main&label=CI)](https://github.com/Ivan-VHS/VentuSample/actions/workflows/ci.yml)
  [![Apache-2.0](https://img.shields.io/github/license/Ivan-VHS/VentuSample)](LICENSE)

[English](README.md) · [Українська](README.uk.md) · [Русский](README.ru.md) · [简体中文](README.zh-CN.md)

**Scope:** local sound generation, parameter editing, offline DSP and file export. VentuSample is not a real-time DAW, VST/AU host, cloud service or hardware audio driver.

## Audio workflow

```mermaid
flowchart LR
  SEED["Seed and generation parameters"] --> GEN["Procedural generator"]
  WAV["WAV input"] --> IO["Import and conversion"]
  MIDI["MIDI data"] --> IO
  GEN --> DSP["Offline DSP pipeline"]
  IO --> DSP
  DSP --> PRESET["Preset and A/B parameter slots"]
  DSP --> OUT["WAV export"]
  UI["Qt 6 desktop"] --> GEN
  UI --> DSP
  UI --> PRESET
```

This is an offline processing workflow. It does not describe a real-time device callback, plugin host or live audio engine.

## Mission & scope

| Work area | What it provides |
|---|---|
| Procedural generation | Samples, presets and repeatable generation settings |
| Parameter workflow | In-session A/B parameter slots |
| Audio processing | Offline DSP and bounded file handling |
| Interchange | WAV import/export, MIDI and sample-rate conversion |
| Extension surface | Plugin SDK and versioned pack manifests with explicit metadata and trust boundaries |
| Desktop | C++20 core with an optional Qt 6 Widgets application |

## Mission & scope

- Seeded procedural stereo generation across 14 documented hip-hop and adjacent profiles.
- Golden-era sample-crate reassembly, weighted drum voicing and deterministic variations.
- Bounded PCM16 WAV import/export, four-slice placement and semitone resampling.
- Offline DSP graph routing with bounded wet/feedback, RMS matching and sample-peak guard.
- Versioned ventusample.pack.v1 and v2 manifests for explicit pack exchange.
- Optional Qt 6 Widgets workstation; desktop compilation depends on Qt SDK availability.

## Architecture & data flow

**Linux desktop**
```sh
sudo apt-get update
sudo apt-get install -y cmake ninja-build g++ qt6-base-dev
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DVENTU_BUILD_DESKTOP=ON -DVENTU_BUILD_TESTS=ON
cmake --build build --parallel 2
ctest --test-dir build --output-on-failure
~~~

**Portable core without Qt**
```sh
cmake -S . -B build-core -DCMAKE_BUILD_TYPE=Release -DVENTU_BUILD_DESKTOP=OFF -DVENTU_BUILD_TESTS=ON
cmake --build build-core --parallel
ctest --test-dir build-core --output-on-failure
~~~

**Windows with MSVC and Qt 6**
```sh
cmake -S . -B build -A x64 -DCMAKE_BUILD_TYPE=Release -DVENTU_BUILD_DESKTOP=ON -DVENTU_BUILD_TESTS=ON
cmake --build build --config Release --parallel 2
ctest --test-dir build -C Release --output-on-failure
```

## Formats and integrations

- Preset contract: [ventusample.preset.v1 schema](schemas/ventusample.preset.v1.schema.json).
- [Documentation index](docs/README.md) · [Reaper pack audit](docs/REAPER_PACK_AUDIT.md) · [Release process](docs/RELEASE.md).
- [Shared ecosystem standards](https://github.com/Ivan-VHS/DAK/blob/main/docs/SHARED_STANDARDS.md).

## Security & trust boundaries

Rendering is offline by default; no background audio capture or network telemetry is part of the audio pipeline. Imported WAV files are untrusted and bounded by format, chunk, frame and size checks. External native libraries are not loaded implicitly. No driver, firmware or system-audio control is performed.

Imported assets must be treated as untrusted data. Validate file sizes, chunk boundaries and declared formats before consuming them.

## Verification

~~~sh
ctest --test-dir build --output-on-failure
~~~

The test targets exercise deterministic generation, plugin routing, WAV boundaries, resampling, MIDI files, offline spectrum analysis and runtime transactions. Desktop UI tests are registered only when Qt Widgets is available. Coverage and fuzzing percentages are not claimed without published reports.

## Performance evidence

Generator and DSP tests validate deterministic and bounded behavior, not real-time playback latency. No fixed microsecond latency, RAM footprint or supported sample-rate matrix is claimed here.

## Compatibility

CMake exposes a portable core and an optional Qt 6 Widgets desktop target. MSVC and GCC/Clang build routes are documented; desktop availability depends on a compatible Qt 6 SDK.

## Documentation & ecosystem

- [Features](docs/FEATURES.md)
- [CRATE Hip-Hop Production Suite](docs/CRATE_PRODUCTION_SUITE.md)
- [Hip-Hop Preset Crate](examples/hip-hop-presets/README.md)
- [Architecture](docs/ARCHITECTURE.md)
- [Quantum Audio Engine](docs/QUANTUM_AUDIO_ENGINE.md)
- [MIDI and resampling](docs/MIDI_AND_RESAMPLING.md)
- [Plugins](docs/PLUGINS.md)
- [Source integration and licensing](docs/SOURCE_INTEGRATION.md)
- [Documentation index](docs/README.md)

The audio-engine, MIDI/resampling, plugin and source-licensing documents define format boundaries and extension points.

Reaper pack exchange is file-based and versioned. Optional Reaper native expression integration is enabled only when a local Reaper source tree is explicitly supplied to CMake; Pytyliki native metrics remain a planned opt-in path.

## Contributing

Read [CONTRIBUTING.md](CONTRIBUTING.md) before changing code or format contracts. Keep changes reviewable, add deterministic tests and use Conventional Commits where required.

## License & legal

Distributed under Apache-2.0. The software is provided “AS IS” under the license terms. Third-party names and marks remain with their owners.

Hosted-service terms, cookies, CORS and OAuth are not applicable to the documented local runtime.

---

<p align="center"><sub>Psychoporter 666 README Standard v1.0 · Ivan-VHS · 2026-11-25 UTC</sub></p>
