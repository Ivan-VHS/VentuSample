<!-- VentuSample README · English · top-tier repository identity v1 -->
<div align="center">
<img src="config/assets/screenshots/ventusample-studio.png" alt="VentuSample native desktop studio screenshot" width="100%" />
<img src="docs/design-system/ventusample-wavefield.svg" alt="VentuSample sound and beat wavefield artwork" width="70%" />

# VentuSample — Hip-Hop Beat & Sample Pack Generator

**Create complete beats. Build cohesive sample packs. Keep every render reproducible.**

[English](README.md) · [Українська](README.uk.md) · [Русский](README.ru.md) · [简体中文](README.zh-CN.md)

<img src="https://img.shields.io/badge/Engine-C%2B%2B20%20%7C%20C11-171717?style=for-the-badge" alt="C++20 and C11 engine" />
<img src="https://img.shields.io/badge/Build-CMake-d4af37?style=for-the-badge" alt="CMake build" />
<img src="https://img.shields.io/badge/Workflow-Local%20%7C%20Seeded-171717?style=for-the-badge" alt="Local seeded workflow" />
</div>

## Overview

VentuSample is a local-first desktop production tool with two primary outputs: complete hip-hop beats and organized sample packs. Musical profiles, BPM, key, groove, sound character and explicit seeds drive repeatable generation. Source audio stays local and is not silently overwritten or uploaded.

## Production capabilities

- Generate full beat loops from a style profile, tempo, key, groove, sound character and seed.
- Build organized one-shots and reusable source material with consistent names and metadata.
- Audition and compare deterministic variations before printing a selected take.
- Export WAV, MIDI where supported, and a versioned pack manifest containing generation settings.
- Support arrangement, chopping, sound design, DSP, analysis, mastering and playback within the beat-and-pack workflow.
- Share a native engine between the desktop workstation and documented game-audio interfaces.

## Creative workflow

```text
Choose a creative direction → set profile, BPM, key and groove → generate variations → audition and refine → export audio, supported MIDI and a manifest.
```

## Quick start

CMake and a C++20/C11-capable native toolchain are required for the engine build. The Qt 6 desktop target is enabled when a compatible Qt 6 installation is available. The native core does not require optional .NET components.

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DVENTU_BUILD_TESTS=ON
cmake --build build --parallel
ctest --test-dir build --output-on-failure
```

## Requirements

The Qt desktop target is enabled only when a compatible Qt 6 installation is available. Optional .NET components are not required by the native core.

## Product boundaries

Generation is local and parameter-driven. WAV is the primary audio deliverable; MIDI export depends on the selected workflow. The Qt desktop target is optional and depends on a compatible Qt 6 installation. The native core can be built without optional .NET components.

## Architecture ownership

Reaper owns creative intent, deterministic orchestration and application workflows. The native engine owns DSP and deadline-sensitive audio processing. Audio-specific functionality belongs in VentuSample.

## Documentation

- [Ventu DAW Studio](docs/VENTU_DAW_STUDIO_V1.md)
- [Product system](docs/PRODUCT_SYSTEM.md)
- [Feature matrix](docs/FEATURES.md)
- [Beat and sample-pack direction](docs/PRODUCT_DIRECTION_PACKS_BEATS_V1.md)
- [Game-audio runtime contract](docs/GAME_AUDIO_RUNTIME_V1.md)
- [Contributing](docs/CONTRIBUTING.md)
- [License](LICENSE)

## Build and test

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DVENTU_BUILD_TESTS=ON
cmake --build build --parallel
ctest --test-dir build --output-on-failure
```

## Contributing and license

Contributions should follow [CONTRIBUTING.md](docs/CONTRIBUTING.md). Licensing terms are in [LICENSE](LICENSE).

---

<sub>Maintained by [Ivan-VHS](https://github.com/Ivan-VHS). Beat and sample generation remains local, parameterized and auditable.</sub>
