# VentuSample: Native Hip-Hop Sample and Music Workstation

![Ivan-VHS](assets/ivan-vhs-brand.svg)

<p align="center"><strong>Deterministic sample creation and multitrack audio production.</strong></p>
<p align="center">[English](README.md) · [简体中文](README.zh-CN.md) · [Русский](README.ru.md) · [Українська](README.uk.md)</p>

> **Design system:** [Shared IVHS design system](design-system/README.md) · [Color](design-system/IVHS_COLOR_SYSTEM_V1.md) · [Typography](design-system/TYPOGRAPHY_SYSTEM_V1.md)


> **Experience system:** [IVHS Design System 2027](https://github.com/Ivan-VHS/Reaper/blob/chore/ivhs-experience-system-2026-12/docs/IVHS_DESIGN_SYSTEM_2027.md) · [Local product profile](docs/IVHS_EXPERIENCE_PROFILE.md)

![Ivan-VHS brand standard](assets/ivan-vhs-brand.svg)

The canonical portfolio lockup follows the **Ivan-VHS brand standard**. Product identity, interoperability references and third-party notices remain distinct.

> Portfolio map: [Ivan-VHS project portfolio](https://github.com/Ivan-VHS/Reaper/blob/main/docs/IVAN_VHS_PORTFOLIO_INDEX.md).
> **Unified experience:** [IVHS Unified Experience 2027](https://github.com/Ivan-VHS/Reaper/blob/main/docs/IVHS_UNIFIED_EXPERIENCE_2027.md)

> **Design convergence:** [IVHS Visual Convergence 2027](https://github.com/Ivan-VHS/Reaper/blob/main/docs/PORTFOLIO_DESIGN_CONVERGENCE_2027.md) · [Product naming](https://github.com/Ivan-VHS/Reaper/blob/main/docs/PRODUCT_NAMING_STANDARD.md)

> **Shared experience system:** [IVHS Modern Editorial 2027](https://github.com/Ivan-VHS/Reaper/blob/main/docs/IVHS_MODERN_EDITORIAL_2027.md).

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

**Explore:** [Architecture](docs/) · [Visual atlas](docs/visual-atlas/IDENTITY.md) · [Releases](https://github.com/Ivan-VHS/VentuSample/releases) · [License](LICENSE)

## Ivan-VHS brand standard

VentuSample uses the canonical Ivan-VHS portfolio wordmark while keeping its audio/DSP product identity distinct.
