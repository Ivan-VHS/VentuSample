
<p align="center"><picture><source media="(prefers-color-scheme: dark)" srcset="assets/readme/hero-banner-dark.svg"><source media="(prefers-color-scheme: light)" srcset="assets/readme/hero-banner-light.svg"><img src="assets/readme/hero-banner-light.svg" alt="VentuSample procedural sample workstation" width="880"></picture></p>
<h1 align="center">VentuSample — Procedural Sample Workstation</h1>
<p align="center"><strong>An offline C++20 workstation for deterministic sample generation, validated WAV import, creative DSP processing and PCM16 export.</strong></p>
<p align="center"><a href="https://github.com/Ivan-VHS/VentuSample/actions/workflows/ci.yml"><img alt="CI" src="https://img.shields.io/github/actions/workflow/status/Ivan-VHS/VentuSample/ci.yml?branch=main&style=flat-square&label=CI"></a> <a href="LICENSE"><img alt="Apache-2.0" src="https://img.shields.io/github/license/Ivan-VHS/VentuSample?style=flat-square"></a></p>

[Quick start](#quick-start) · [Revival](#documentation-revival) · [Visuals](#visual-overview) · [Architecture](#architecture) · [Docs](docs/README.md)

> **Product boundary:** VentuSample renders and processes audio offline. It is not a real-time audio engine, DAW, VST/AU host or cloud service. The optional Qt 6 desktop shell is separate from the portable DSP/core build. Plugin discovery is metadata-only unless an explicitly reviewed native handler is registered.

## Quick start

**Requirements:** CMake 3.21+, a C++20 compiler (GCC, Clang or MSVC) and Git. Qt 6 Widgets is required for the desktop application; the core can be built without Qt. Ninja is optional.

Linux desktop build (Ubuntu 24.04 packages used by CI):

The schema is published at `schemas/ventusample.preset.v1.schema.json`. Presets are local files; there is no cloud sync or claim of authorship over the audio they describe.

## Live desktop capture

<p align="center"><a href="assets/screenshots/ventusample-studio.png"><img src="assets/screenshots/ventusample-studio.png" alt="Real Windows desktop capture of VentuSample" width="100%"></a></p>
<p align="center"><sub>1920×1080 · Click the image to open the original PNG.</sub></p>

Genuine screenshot of VentuSample running on the Windows CI desktop. The image is captured from the built Qt application; the banner and data-flow diagram are separate original SVG illustrations.

### Architecture at a glance

<p align="center"><img src="assets/readme/workflow.svg" alt="VentuSample implemented data flow" width="100%"></p>

Implemented path: parameters and seed → C++20 renderer → stereo buffer → offline processing → PCM16 WAV and JSON manifest.


[![C++20 CI](https://img.shields.io/github/actions/workflow/status/Ivan-VHS/VentuSample/ci.yml?branch=main&label=C%2B%2B20%20CI)](https://github.com/Ivan-VHS/VentuSample/actions/workflows/ci.yml)  [![Qt desktop jobs](https://img.shields.io/github/actions/workflow/status/Ivan-VHS/VentuSample/ci.yml?branch=main&label=Qt%20desktop%20jobs)](https://github.com/Ivan-VHS/VentuSample/actions/workflows/ci.yml)  [![License](https://img.shields.io/github/license/Ivan-VHS/VentuSample)](LICENSE)


> **Scope:** VentuSample is a native C++20 workstation for deterministic, procedural sample-pack generation and offline WAV processing. It has a Qt 6 desktop interface when Qt is available and a portable DSP/core build. It is not a hosted web demo, browser sandbox, DAW, audio-device host or production audio service. Documentation was checked against `main` on **2026-11-22**.

## Purpose and boundaries

VentuSample creates local hip-hop sample packs from explicit parameters and a seed. It can render audio, process supported WAV files through offline DSP, and write versioned JSON manifests describing the settings and outputs. It does not need a DAW, audio interface, network connection or hosted backend.

The intended audience is beatmakers, sound designers, audio developers, QA engineers and reviewers who need deterministic, inspectable sample generation and repeatable offline processing.

### What is implemented

| Area | Implemented behavior | Boundary |
|---|---|---|
| Procedural generator | Full Loop, Melody, Drums, Bass and One-Shot Kit outputs | local rendering; fixed seed/settings reproduce the same render |
| Audio export | stereo PCM16 WAV and versioned JSON manifest | local files; existing output files are not overwritten |
| WAV import | supported PCM16 mono/stereo source files | validated size, frame count, sample rate and format |
| Quantum Audio Engine | 133 typed module identities and 21 reusable processing kernels | creative offline processing, not physical quantum computation |
| Migrated C11 processing | bounded WAV I/O, filters, compressor, saturation, limiter and measurements | isolated C11 target, offline buffers |
| Offline spectrum analysis | FFT peak, spectral centroid and 85% rolloff from an existing buffer | bounded 256–65,536 point FFT; no device access |
| Sample-rate conversion | deterministic linear preview and 16-tap Blackman-windowed sinc for mono/stereo buffers | offline processing only; sinc path applies an anti-alias cutoff when downsampling |
| MIDI file inspection | parses Standard MIDI File format 0/1, notes, tempo and time signature | bounded read-only parser; no MIDI device or playback path |
| Stochastic Router | optional seeded routing through eight built-in processors | offline buffer processing; disabled by default |
| Plugin Manager | 19 built-in tools and a reviewed C++20 handler API | manifest discovery is metadata-only; no arbitrary DLL/SO loading |
| Atomic-Quantum 133 | separate bounded classical simulation subset | no quantum hardware access |
| Reaper bridge | optional C17 integer-expression ABI at build time | explicit local source path; not part of the audio DSP path |

The 14 generator profiles are Boom Bap, Billionaire Golden Era, East Coast, Harlem Dip-Trap, G-Unit, Modern Trap, Atlanta Trap, UK Drill, UK Grime, Memphis, Jazz Rap, G-Funk, Boom Trap and Cripple Trill.

The application is not a real-time audio engine. Rendering and DSP run offline on worker threads; there is no audio-device callback, playback hot-swap, VST/AU host, arbitrary third-party plugin loader or DAW project automation.

The Windows screenshot below is a capture of the desktop application, not a browser preview.


## Reaper integration

VentuSample optionally links Reaper's versioned C17 ABI for bounded integer-expression evaluation and exact selfhood lookup. This integration is control-language infrastructure only: waveform generation, sample placement, stochastic routing, offline DSP, audio buffers, Qt and export remain native C++20. Reaper is not executed on a real-time audio path and is not a general-purpose plugin loader. See [Reaper runtime integration](docs/REAPER_RUNTIME_INTEGRATION.md).

## Plugin execution policy

The native plugin host now validates render parameters and applies a per-request output budget, execution correlation and operational health metrics. See [Plugin execution policy](docs/PLUGIN_EXECUTION_POLICY.md). The soft deadline is observed after handler return; it is not forceful cancellation.

## Quick Start

### Requirements

- CMake **3.21 or newer**.
- A C++20 compiler: GCC, Clang or MSVC.
- Git.
- Qt **6 Widgets** for the desktop application. The DSP/core library and non-Qt tests can still be built when Qt is unavailable.
- Ninja is optional, but is used by the Linux CI desktop job.

The project does not require Python or Node.js to render audio. Python 3.10–3.12 is used by CI for project-contract and engineering validation scripts.

### Linux: build the desktop workstation

On Ubuntu 24.04, install the same toolchain packages used by CI:

```sh
sudo apt-get update
sudo apt-get install -y cmake ninja-build g++ qt6-base-dev
git clone https://github.com/Ivan-VHS/VentuSample.git
cd VentuSample
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DVENTU_BUILD_DESKTOP=ON -DVENTU_BUILD_TESTS=ON
cmake --build build --parallel 2
ctest --test-dir build --output-on-failure
./build/VentuSample
~~~

Portable core without Qt:

~~~sh
cmake -S . -B build-core -DCMAKE_BUILD_TYPE=Release -DVENTU_BUILD_DESKTOP=OFF -DVENTU_BUILD_TESTS=ON
cmake --build build-core --parallel
ctest --test-dir build-core --output-on-failure
~~~

Windows uses MSVC and Qt 6:

~~~sh
cmake -S . -B build -A x64 -DCMAKE_BUILD_TYPE=Release -DVENTU_BUILD_DESKTOP=ON -DVENTU_BUILD_TESTS=ON
cmake --build build --config Release --parallel 2
ctest --test-dir build -C Release --output-on-failure
~~~

## Documentation revival

| Before | Revival documentation |
|---|---|
| Single static hero | Paired light/dark SVG hero with accessible fallback |
| Generator, DSP and desktop UI described together | Clear offline-rendering pipeline and explicit product boundaries |
| Screenshot and workflow visual not consistently distinguished | Real Studio capture paired with a separately labelled data-flow illustration |
| Build choices spread across long instructions | Linux desktop, Windows desktop and Qt-free core paths shown separately |
| Feature status spread across detailed pages | Short implementation matrix linked to DSP, plugin and architecture contracts |

This is a documentation refresh, **not a software version or release announcement**. Rendering behavior and maturity remain defined by code, tests, manifests and schemas.

## Implemented scope

| Area | Current behavior | Boundary |
|---|---|---|
| Procedural generator | Loop, Melody, Drums, Bass and One-Shot Kit outputs; 14 generator profiles | Deterministic when seed and settings are fixed |
| Audio I/O | PCM16 WAV import/export and versioned JSON manifest | Validated local files; no cloud sync |
| Offline DSP | Filters, saturation, linked stereo compression, limiting and measurements | Offline buffers; no audio-device callback |
| Quantum Audio Engine | Typed module catalogue and reusable processing kernels | Creative DSP terminology, not physical quantum computation |
| Stochastic Router | Optional seeded routing through built-in processors | Offline processing; disabled by default |
| Plugin Manager | Built-in tools and reviewed C++ handler API | Metadata discovery does not load arbitrary DLL/SO files |
| MIDI / analysis | Bounded MIDI inspection and offline FFT measurements | No MIDI device or playback path |
| Reaper bridge | Optional C17 integer-expression ABI | Explicit local source path; not the DSP engine |

## Visual overview

<table><tr><td width="50%"><a href="assets/screenshots/ventusample-studio.png"><img src="assets/screenshots/ventusample-studio.png" alt="Captured VentuSample desktop workstation" width="100%"></a><p><sub><strong>Real desktop capture</strong> — the running application, not a mock-up.</sub></p></td><td width="50%"><img src="assets/readme/workflow.svg" alt="VentuSample parameters, generator, audio buffer, offline DSP and WAV export" width="100%"><p><sub><strong>Architecture illustration</strong> — audio data path, not a UI screenshot.</sub></p></td></tr></table>

## Architecture

~~~mermaid
flowchart LR
  A[Parameters + seed] --> B[C++20 generator]
  B --> C[Stereo float buffer]
  C --> D[Optional offline DSP / routing]
  D --> E[PCM16 WAV]
  D --> F[Versioned JSON manifest]
  G[Qt 6 desktop shell] --> A
  H[Validated WAV input] --> D
  I[Native tests] --> B
~~~

## Configuration and trust

There is no root .env, account system, API token or network requirement. Actual CMake options:

| Option | Default | Purpose |
|---|---:|---|
| VENTU_BUILD_DESKTOP | ON | Build the Qt 6 Widgets desktop target when available |
| VENTU_BUILD_TESTS | ON | Build native tests |
| VENTU_ENABLE_SANITIZERS | OFF | Enable ASan/UBSan on supported GCC/Clang builds |
| REAPER_SOURCE_DIR | empty | Explicit local Reaper checkout for the optional expression bridge |

Plugin manifests are discovered as metadata. A plugin remains inactive until an explicitly reviewed native C++ handler is attached; arbitrary entrypoints and DLL/SO payloads are not loaded.

## Repository map

| Path | Responsibility |
|---|---|
| src/ | C++20 generator, renderer, DSP kernels, plugin manager, Qt UI and optional bridge |
| src/compat/pytyliki-dsp/ | Migrated C11 buffer-processing library |
| integrations/cockos-reaper/ | Optional REAPER Lua helper actions |
| tests/ | Native DSP, generator, manifest, UI and regression tests |
| schemas/ | Versioned preset, plugin and report contracts |
| docs/ | Audio pipeline, plugins, presets, architecture and UI contracts |
| assets/readme/ | Theme-aware hero and workflow illustration |
| assets/screenshots/ | Captured desktop UI |
| .github/workflows/ | Native CI and project-quality checks |

## Verification and current status

~~~sh
cmake --build build --config Release --parallel
ctest --test-dir build -C Release --output-on-failure
git diff --check
~~~

See [Architecture](docs/ARCHITECTURE.md), [Features](docs/FEATURES.md), [Plugin Manager](docs/PLUGINS.md), [MIDI and resampling](docs/MIDI_AND_RESAMPLING.md) and [Quantum Audio Engine](docs/QUANTUM_AUDIO_ENGINE.md). CI screenshots are workflow artifacts; do not infer a public web deployment or tagged Windows release from a passing test.

## Contributing

Read [CONTRIBUTING.md](CONTRIBUTING.md), [README Visual Standard](docs/README_VISUAL_STANDARD.md) and [SECURITY.md](SECURITY.md). Changes to DSP, file bounds, manifests or plugin lifecycle need focused native tests.

## License

[Apache-2.0](LICENSE).
