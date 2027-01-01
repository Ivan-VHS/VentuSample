<!-- VentuSample README · English · top-tier repository identity v1 -->
<!-- VentuSample / editorial README identity 2027 -->
<div align="center">
<img src="docs/brand/readme-cover-2027.svg" alt="VentuSample editorial identity cover" width="100%" />
<h1>VentuSample — Hip-Hop Beat &amp; Sample Pack Generator</h1>
<p><strong>Create complete beats. Build cohesive sample packs. Keep every render reproducible.</strong></p>
<p><a href="README.md">English</a> · <a href="README.uk.md">Українська</a> · <a href="README.ru.md">Русский</a> · <a href="README.zh-CN.md">简体中文</a></p>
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

## Visual identity and evidence

The cover is an editorial identity asset, not an application screenshot. Wavefield or workflow artwork is presented only as a conceptual or technical illustration. Product captures must be taken from a runnable desktop build and carry the exact commit, build profile, audio backend and capture environment; no generated artwork is labelled as a rendered beat or live DAW screen.

---

> 声有其源，节奏有其序。
