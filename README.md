# VentuSample — Native Hip-Hop Sample Generator & Audio Workstation

> A desktop music-production environment for procedural sample creation, beat building, multitrack recording, mixing, and offline rendering.

[English (US)](README.md) · [Українська](README.uk.md) · [Русский](README.ru.md) · [简体中文](README.zh-CN.md)

<p align="center"><img src="docs/uiux/concept-board.svg" alt="VentuSample music workstation concept board" width="100%"></p>
<p align="center"><sub>Visual concept reference — see the feature and implementation notes below for current status.</sub></p>

VentuSample combines a reproducible sample generator with a growing native DAW workflow. Its portable engine uses C11 DSP components and a C++20 multitrack graph; the desktop application is built with Qt 6. The project focuses on local audio production, repeatable generation, inspectable pack metadata, and explicit device selection.

## Creative and production features

- **Procedural sample generation:** seeded stereo patterns across 14 hip-hop and adjacent style profiles.
- **Sample editing workflow:** import supported WAV sources, choose 4/8/16/32 cuts per bar, and apply semitone resampling.
- **Audio export:** write PCM16 WAV files with peak and RMS metadata.
- **Pack integrity:** versioned manifests, bounded asset inspection, and deterministic metadata comparison.
- **Ventu DAW v1:** create tracks and buses, arrange audio clips, manage alternate takes, record from a selected input, and play through a selected output device.
- **Mix and print:** control gain, pan, mute, solo, record-arm and routing; print the project mix through the offline mastering path.
- **Optional effects and composition:** native VST3 hosting can be enabled with the official Steinberg SDK; an optional local C# engine supports arrangement and full-song rendering when .NET 10 is installed.

## Technology and requirements

| Component | Requirement |
|---|---|
| Native engine | C11 and C++20 |
| Build | CMake 3.21+ |
| Desktop UI | Qt 6 Widgets and Qt Multimedia |
| Optional composition engine | .NET 10 SDK |
| Optional VST3 hosting | Compatible Steinberg SDK setup |

Neural model weights are not bundled. The documented music engine uses its procedural backend; the optional .NET engine is not required for the native core build.

## Build and test

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DVENTU_BUILD_TESTS=ON
cmake --build build --parallel
ctest --test-dir build --output-on-failure
```

The desktop target is enabled when a compatible Qt 6 installation is available. CMake reports when the optional .NET engine is skipped.

## Current DAW boundaries

VentuSample is a real but deliberately limited DAW foundation, not a claim of feature parity with mature audio workstations. The current desktop interface does not yet provide complete project save/recovery, undo/redo, waveform editing, clip drag/trim/fades, MIDI instruments, a piano roll, automation and send editors, plug-in state persistence, automatic plug-in delay compensation, or certified hard-real-time audio.

VST3 plug-ins execute native code in-process; load only trusted modules. Device input and output are selected explicitly.

## Documentation

- [Architecture and implementation map](ARCHITECTURE.md)
- [Repository Atlas generator](tools/repository_atlas.py)
- [Visual concept board](docs/uiux/concept-board.svg)
- [Contributing](CONTRIBUTING.md) · [Security](SECURITY.md) · [License](LICENSE)

## Search terms

hip-hop sample generator · beat making software · procedural drum patterns · native audio workstation · multitrack recording · WAV sample slicing · offline audio rendering · C++20 DSP · Qt 6 DAW · VST3 effects
