# VentuSample — offline audio sample generator and DSP workstation

> A deterministic, seed-driven hip-hop sample maker with a C11 DSP layer, C++20 audio core, bounded WAV processing and an optional Qt desktop workstation.

[![VentuSample CI](https://github.com/Ivan-VHS/VentuSample/actions/workflows/ci.yml/badge.svg?branch=main)](https://github.com/Ivan-VHS/VentuSample/actions/workflows/ci.yml)
[![Quality & Repeatability](https://github.com/Ivan-VHS/VentuSample/actions/workflows/quality-repeatability-native.yml/badge.svg?branch=main)](https://github.com/Ivan-VHS/VentuSample/actions/workflows/quality-repeatability-native.yml)
[![CodeQL](https://github.com/Ivan-VHS/VentuSample/actions/workflows/codeql.yml/badge.svg?branch=main)](https://github.com/Ivan-VHS/VentuSample/actions/workflows/codeql.yml)

VentuSample generates reproducible audio samples and production materials from explicit seeds, style profiles and bounded parameters. The portable engine combines a C11 DSP layer with a C++20 core for offline sample generation, looping, slicing, resampling, effects routing and PCM16 WAV pack export. The Qt 6 workstation is an optional desktop front end—not a real-time DAW or plugin host.

<p align="center"><img src="assets/readme/hero-banner-dark.svg" alt="VentuSample dark hero banner for the deterministic offline audio sample generator and DSP workstation" width="100%"></p>

<p align="center"><img src="assets/screenshots/ventusample-studio.png" alt="Saved VentuSample Windows desktop capture showing CRATE generator, sound profile and local audio settings" width="100%"></p>

<sub>Saved Windows application capture committed on 2026-11-21. The latest native desktop capture/build currently fails; this image is a prior repository snapshot, not a capture of the current commit.</sub>

## From an idea to a finished sample

- Generate deterministic audio from a seed, style profile and explicit parameters.
- Import bounded mono/stereo PCM16 WAV, place slices and resample by semitone.
- Combine loops, melody, drums and bass with shared timing, swing and controlled variation.
- Route audio through bounded offline DSP graphs with wet/feedback limits and peak protection.
- Export PCM16 WAV assets and versioned pack manifests with source and render metadata.
- Keep generation offline; no hidden audio capture, background network service or implicit device control is required.

## Sound design with a predictable signal path

    Seed + profile + parameters
              │
              ▼
    Deterministic generator
              │
              ▼
    C11 DSP layer → C++20 audio core
              │
              ├─ offline effects and analysis
              ▼
    PCM16 WAV assets + versioned pack manifest

The generator is deterministic for the same supported inputs and seed. Results remain bounded by the selected profile, implementation and file format. VentuSample is not a real-time DAW, VST/AU host, cloud service or hardware audio driver.

## Build the workstation

**Requirements:** CMake 3.21+, a C11 compiler, a C++20 compiler and Git. Qt 6 Widgets is optional for the desktop application.

Build the portable core and run its tests without Qt:

~~~sh
cmake -S . -B build-core -DCMAKE_BUILD_TYPE=Release -DVENTU_BUILD_DESKTOP=OFF -DVENTU_BUILD_TESTS=ON
cmake --build build-core --parallel
ctest --test-dir build-core --output-on-failure
~~~

The optional desktop configuration uses Qt 6:

~~~sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DVENTU_BUILD_DESKTOP=ON -DVENTU_BUILD_TESTS=ON
cmake --build build --parallel 2
ctest --test-dir build --output-on-failure
~~~

The latest checked mainline run on 2026-12-08 showed a failing VentuSample CI run, while the Quality, Repeatability and Native Contract workflow passed. The latest Windows desktop build reported C++ compilation errors in src/mainwindow.cpp; the portable core and desktop UI must therefore be treated as separate verification surfaces. Use the live badges above and inspect [Actions](https://github.com/Ivan-VHS/VentuSample/actions) for the newest result.

## Explore the sound engine

- [Feature matrix](docs/FEATURES.md) · [CRATE production suite](docs/CRATE_PRODUCTION_SUITE.md)
- [Creative Session v1](docs/VENTUSAMPLE_CREATIVE_SESSION_V1.md) · [Hip-hop preset crate](examples/hip-hop-presets/README.md)
- [Architecture](docs/ARCHITECTURE.md) · [DSP and resampling](docs/MIDI_AND_RESAMPLING.md)
- [Engineering governance](docs/ENGINEERING_GOVERNANCE_V1.md) · [Documentation index](docs/README.md)

## The creative contract

Deterministic inputs. Bounded processing. Explicit file formats. Offline rendering. No hidden capture, implicit device control or background network behavior.

Read [CONTRIBUTING.md](CONTRIBUTING.md) before changing the engine, DSP behavior or pack formats. VentuSample is distributed under [Apache-2.0](LICENSE).