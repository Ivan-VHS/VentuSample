# VentuSample: Native Hip-Hop Sample and Music Workstation

> **Product experience:** [IVHS Modern Product System 2027](docs/IVHS_MODERN_PRODUCT_SYSTEM_2027.md)

> **Design system:** [Shared IVHS design system](design-system/README.md) · [Color](design-system/IVHS_COLOR_SYSTEM_V1.md) · [Typography](design-system/TYPOGRAPHY_SYSTEM_V1.md)


> Portfolio map: [Ivan-VHS project portfolio](https://github.com/Ivan-VHS/Reaper/blob/main/docs/IVAN_VHS_PORTFOLIO_INDEX.md).
> **Portfolio design standard:** [Ivan-VHS Portfolio Brand Standard](https://github.com/Ivan-VHS/Reaper/blob/main/docs/IVAN_VHS_PORTFOLIO_BRAND_STANDARD_V1.md) — shared presentation, typography, accessible interaction and product-specific palette ownership.

> **Portfolio design:** [IVHS Modern 2027 — shared visual and interaction standard](https://github.com/Ivan-VHS/Reaper/blob/0c7c6a599862b29cdb51e11000d745babe6e38b3/docs/IVHS_PORTFOLIO_DESIGN_SYSTEM_2027.md). Product-specific identity and domain semantics remain authoritative.

VentuSample is a desktop audio workstation for arranging, recording, mixing and mastering audio, alongside its deterministic sample generator. Its portable engine combines C11 DSP components with a C++20 multitrack graph. The Qt 6 desktop application uses Qt Multimedia for explicit audio-device input/output; native VST3 effect hosting is optional and uses the official Steinberg SDK.

## Features

- Native desktop interface built with Qt 6 Widgets.
- C++20 and C11 core for procedural generation, sample handling and offline DSP.
- Seeded, reproducible stereo patterns across 14 hip-hop and adjacent style profiles.
- WAV import for PCM16, PCM24 and IEEE Float32 sources, with selectable 4/8/16/32 cuts per bar and semitone resampling.
- PCM16 WAV export with peak and RMS metadata.
- Pack manifests, bounded asset inspection and deterministic metadata comparison.
- Optional local C# music engine for arrangement and full-song rendering when the .NET 10 SDK is available.

## Technology and requirements

- CMake 3.21 or newer.
- C++20 and C11 toolchains.
- Qt 6 Widgets for the native desktop interface.
- .NET 10 SDK for the optional C# composition and rendering engine.

The CMake project can keep the native core buildable when the optional .NET SDK is unavailable. Neural model weights are not bundled; the music engine uses its documented procedural backend.

## Build and test

~~~bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DVENTU_BUILD_TESTS=ON
cmake --build build --parallel
ctest --test-dir build --output-on-failure
~~~

The desktop target is enabled when a compatible Qt 6 installation is available. CMake reports when the optional .NET music engine is skipped.

## Project scope

VentuSample owns music production, sample generation, offline synthesis and audio rendering in this project family. Other applications can consume exported audio or reviewed pack data without embedding a second production engine.

## Documentation

- [Project contract](docs/UNIFIED_PROJECT_CONTRACT.md)
- [Rhythm and render cohesion](docs/QUALITY_MONOLITH_RHYTHM.md)
- [Hip-hop preset examples](examples/hip-hop-presets/README.md)
- [Getting started](GETTING_STARTED.md)

## Contributing and license

See [CONTRIBUTING.md](CONTRIBUTING.md), [SECURITY.md](SECURITY.md) and [LICENSE](LICENSE).
