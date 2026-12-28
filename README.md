# VentuSample

<p align="center"><strong>Deterministic sample creation and multitrack audio production.</strong></p>
<p align="center">[English (US)](README.md) · [Українська](README.uk.md) · [简体中文](README.zh-CN.md) · [Русский](README.ru.md)</p>

<p align="center"><img src="docs/uiux/concept-board.svg" alt="VentuSample visual concept board" width="100%"></p>
<p align="center"><sub>Product concept preview; current capabilities and maturity are documented below.</sub></p>

[Project Atlas](https://cdn.jsdelivr.net/gh/Ivan-VHS/VentuSample@main/PROJECT_ATLAS.html) · [Manifest](project-atlas/atlas.json) · [Atlas builder](tools/project_atlas.py)

## Overview

VentuSample combines a procedural sample generator with a multitrack audio workstation. Its central design goal is repeatable offline audio creation: generation parameters and seeds can be recorded, clips can be arranged into tracks and buses, and the supported render path can produce PCM16 WAV output. The audio-production and DSP responsibilities stay inside VentuSample rather than being scattered across unrelated platform repositories.

## Core capabilities

- Generate sample material from bounded parameters and recorded seeds.
- Arrange WAV clips, alternate takes, tracks, buses, and sends.
- Mix and export PCM16 WAV through the offline rendering path.
- Inspect audio levels and manage supported input/output devices.
- Use a portable core build profile independently from the Qt desktop workstation.

## A reproducible session

Start with a known sample-generation preset or an explicit parameter set. Preserve the seed and source references so the result can be regenerated. Import or create WAV material, arrange clips and alternate takes, route tracks through buses and sends, and review levels before export. Treat the exported file, session description, and any analysis report as separate artifacts. Compare results only when sample rate, channel layout, bit depth, render settings, and source material are known.

Suggested sequence: generate or import → inspect → arrange → route → mix → render → verify. Keep a copy of the session configuration and source assets alongside the final delivery, while respecting their licenses.

## Architecture

The portable CMake profile builds the core without requiring the desktop workstation. The Qt workstation is a distinct desktop profile and should be validated independently. Optional VST3 hosting depends on the official Steinberg SDK and its license/installation conditions. Offline rendering owns the documented PCM16 WAV export path; optional devices and plug-in hosting depend on the host system and are not implied by a portable core build.

The portable release profile is the recommended baseline for core validation. The Qt workstation is a separate product surface and should be built and exercised with the required desktop dependencies installed. Optional plugin support must be validated against the exact SDK version and host configuration.

## Build the portable core

~~~sh
cmake --preset portable-release
cmake --build --preset portable-release --parallel 2
ctest --preset portable-release
~~~

The portable profile builds the core without requiring the Qt desktop workstation. It is a useful CI and contributor baseline.

## Verification and delivery

A repeatable audio result needs more than a project name: record the generation seed, parameter values, source files, sample rate, channel count, render format, and software revision. Avoid clipping and verify the exported file rather than relying only on the visual state of the mixer. Keep the original source and the rendered deliverable distinct. When comparing renders, use the same input material and settings or explain every difference.

- Confirm the generated file exists and inspect its duration, channels, sample rate, and encoding.
- Listen to the rendered output; visual meters alone cannot validate audio quality.
- Keep the project revision, preset/seed, and source-asset provenance with the delivery.

## Maturity and limitations

The portable core build does not prove that the Qt desktop application has been packaged for every platform. Optional VST3 hosting is conditional on the official Steinberg SDK. Device enumeration, real-time audio behavior, and latency depend on operating system, drivers, interface, sample rate, and buffer settings. An offline render result is not a claim that a live hardware session was tested.

Do not infer real-time device support, low latency, universal plug-in compatibility, or hardware acceleration from a successful offline render. Those capabilities require separate tests on the intended system and audio interface.

## Engineering and contribution

Preserve the division between audio ownership and platform integration. Add tests for deterministic generation, file handling, routing, and render boundaries. Document supported formats and device behavior without claiming universal driver support. Do not commit copyrighted sample packs, private recordings, user presets containing sensitive paths, generated build directories, or unlicensed plug-in SDK content. PR descriptions should include a reproducible session or fixture and the validation commands used.

Issues should include a small reproducible project, relevant media properties, operating system, device/driver information, and exact build or render command. Never publish private recordings or third-party content without permission.

## Documentation

[Architecture and documentation](docs/) · [Visual identity atlas](docs/visual-atlas/IDENTITY.md) · [Reaper media-pipeline integration](reaper-ops/media_pipeline.rpr) · [Integration contract](reaper-ops/README.md) · [Releases](https://github.com/Ivan-VHS/VentuSample/releases) · [License](LICENSE) · [Licensing & collaboration](LICENSING_AND_COLLABORATION.md)

---

<p align="center"><sub>VentuSample · Deterministic sample generation · Multitrack production · Four languages</sub></p>
