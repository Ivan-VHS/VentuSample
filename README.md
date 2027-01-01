<!-- VentuSample README · en · project maintainer: Ivan-VHS -->
<div align="center">
<img src="assets/screenshots/ventusample-studio.png" alt="VentuSample native desktop studio screenshot" width="100%" />
<img src="design-system/ventusample-wavefield.svg" alt="VentuSample sound and beat wavefield artwork" width="48%" />

# VentuSample — Hip-Hop Beat & Sample Pack Generator

**Create complete beats. Build cohesive sample packs. Keep every render reproducible.**

[English](README.md) · [Українська](README.uk.md) · [Русский](README.ru.md) · [简体中文](README.zh-CN.md)

<img src="https://img.shields.io/badge/Engine-C%2B%2B20%20%7C%20C11-171717?style=for-the-badge" alt="C++20 and C11" />
<img src="https://img.shields.io/badge/Build-CMake-f0c94a?style=for-the-badge" alt="CMake" />
<img src="https://img.shields.io/badge/Workflow-Local%20%26%20reproducible-171717?style=for-the-badge" alt="Local reproducible workflow" />
<img src="https://img.shields.io/badge/README-4_languages-f0c94a?style=for-the-badge" alt="Four languages" />
</div>

## About

VentuSample is a local-first desktop production tool with two primary outcomes: full hip-hop beats and organized sample packs. Musical profiles, BPM, key, groove, sound character and explicit seeds drive repeatable generation; source audio stays local and is not silently overwritten or uploaded.

## Main creative flow

`Choose a direction → set profile, BPM, key and groove → generate variations → audition and refine → export audio, MIDI when applicable, and a manifest.`

## Creative capabilities

- Beat Generator creates full loops from a style profile, tempo, key, groove, sound character and seed.
- Sample Pack Builder creates organized one-shots and reusable source material with consistent naming and metadata.
- Audition and compare deterministic variations before printing the selected take.
- Export WAV, MIDI when applicable, and a versioned pack manifest with generation settings.
- Arrangement, chopping, sound design, DSP, analysis, mastering and playback support the beat-and-pack workflow.
- A shared native engine supports the desktop workstation and documented game-audio interfaces.

## Technology

| Area | Details |
|---|---|
| Native engine | C++20 / C11 |
| Desktop | Native Qt 6 when available |
| Build and tests | CMake + CTest |
| Rendering | Local, seed-driven and parameterized |
| Outputs | WAV, MIDI where supported, versioned manifests |

## Build and test

Build the native engine and run its test suite.

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DVENTU_BUILD_TESTS=ON
cmake --build build --parallel
ctest --test-dir build --output-on-failure
```

The Qt desktop target is enabled when a compatible Qt 6 installation is available. The native core does not require optional .NET components.

## Product boundaries

Generation is local and parameter-driven. The native core can be built without optional .NET components; the Qt desktop target is enabled only when a compatible Qt 6 installation is available. WAV is the primary audio deliverable; MIDI export depends on the relevant workflow.

## Documentation

- [Ventu DAW Studio](docs/VENTU_DAW_STUDIO_V1.md)
- [Product system](PRODUCT_SYSTEM.md)
- [Feature matrix](docs/FEATURES.md)
- [Beat and sample-pack direction](docs/PRODUCT_DIRECTION_PACKS_BEATS_V1.md)
- [Game-audio runtime contract](docs/GAME_AUDIO_RUNTIME_V1.md)
- [Contributing](CONTRIBUTING.md)
- [License](LICENSE)

## Maintainer

[ Ivan-VHS ](https://github.com/Ivan-VHS)

## Visual asset upscaling

This repository includes the optional [VHS Upscale Fabric workflow](upscaling/README.md) for bounded, offline image enlargement. Install its isolated dependency with `python -m pip install -r tools/requirements-upscale.txt`, then run `python tools/upscale_assets.py path/to/image.png --scale 2`. The repository profile and its schema are in `upscaling/`; original source assets are never overwritten.
