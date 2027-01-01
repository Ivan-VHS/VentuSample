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
| Canonical workflows and production policy | Reaper (.rpr) |\n| Native engine | C++20 / C11 |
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


Reaper owns creative intent and deterministic orchestration; native DSP owns deadline-sensitive audio processing.

## Reaper-first architecture

Reaper (`.rpr`) is the canonical language for this repository's application logic, domain rules, workflow orchestration, validation, tests and developer tools. Native components are retained only for the documented platform, ABI, hardware, rendering, media or real-time boundaries. Python is not an accepted target dependency for shipped runtime or first-party tooling; remaining legacy paths are migration work and must be replaced behavior-first with parity evidence. See [Reaper-first architecture](docs/REAPER_FIRST_ARCHITECTURE_V1.md).

## Maintainer

[ Ivan-VHS ](https://github.com/Ivan-VHS)

<!-- REPO_LAYOUT_START -->
## Repository Structure

| Path | Description |
| :--- | :--- |
| `src/` | Source code, core runtime, modules, apps, and platform components (33 moved) |
| `tests/` | Tests, conformance suites, benchmarks, audits, and verification evidence (2 moved) |
| `docs/` | Documentation, translations, architecture specs, sites, and licenses (52 moved) |
| `scripts/` | Build manifests, automation scripts, packaging, deploy, and release tooling (13 moved) |
| `config/` | Configuration files, dotfiles, contracts, schemas, policies, assets, and layout map (`config/LAYOUT_MAP.json`) (66 moved) |
| `.github/` | GitHub Actions workflows and repository automation |

> Full path mapping from the previous layout is recorded in [`config/LAYOUT_MAP.json`](config/LAYOUT_MAP.json).
<!-- REPO_LAYOUT_END -->
