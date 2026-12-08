# VentuSample


## 🧸 Kids’ Corner

**What is this?** VentuSample is a small sound workshop. It creates audio samples from settings and processes them on your computer without needing a live audio engine.

**How do I use it?** Start with **Build and try** above and follow the documented steps. Keep the seed and settings when you want to make the same result again.

[Quick start](#build-the-workstation) · [Feature matrix](docs/FEATURES.md) · [Creative Session](docs/VENTUSAMPLE_CREATIVE_SESSION_V1.md) · [Hip-hop preset crate](examples/hip-hop-presets/README.md) · [CRATE production suite](docs/CRATE_PRODUCTION_SUITE.md) · [Architecture](docs/ARCHITECTURE.md)

[Feature overview](docs/FEATURES.md) · [Hip-hop preset crate](examples/hip-hop-presets/README.md) · [Architecture](docs/ARCHITECTURE.md) · [Engineering governance](docs/ENGINEERING_GOVERNANCE_V1.md) · [Source and licensing](docs/SOURCE_INTEGRATION.md) · [Visual profile](docs/VISUAL_PROFILE_1993_2026.md)

[English](README.md) · [Українська](README.uk.md) · [Русский](README.ru.md) · [简体中文](README.zh-CN.md)

## CRATE workbench visual preview

<p align="center"><img src="assets/readme/screenshots/workbench-preview.jpg" alt="VentuSample CRATE design preview showing audio waveform, drum pattern and production arrangement panels" width="100%"></p>

<sub>Visual design concept only. The displayed waveform, beat grid and audio-session details are illustrative and are not generated audio or a live render.</sub>

## From an idea to a finished sample

- **Generate from a seed.** Recreate a render from explicit seeds, parameters and one of 14 built-in procedural style profiles.
- **Shape source material.** Import bounded mono/stereo PCM16 WAV, place four slices and resample by semitone.
- **Build a groove.** Combine loops, melody, drums and bass with shared timing, swing and controlled variation.
- **Process offline.** Route audio through bounded DSP graphs with explicit wet/feedback limits, RMS control and sample-peak protection.
- **Print portable packs.** Export PCM16 WAV assets and versioned manifests; preserve metrics and source metadata.
- **Preserve creative intent.** The Creative Session v1 model records deterministic seed/preset/timing, source hashes/licence IDs and ordered operations; automatic generator capture and UI persistence remain pending.
- **Work from a desktop or core build.** The Qt 6 Widgets interface is optional; the portable engine can be built without it.

## Sound design with a predictable signal path

A seed, profile and parameter set feed the deterministic generator. The C11 DSP layer and C++20 core shape the result, then write bounded PCM16 WAV assets and a versioned pack manifest. The desktop interface configures the process; it does not turn the engine into a real-time audio host.

VentuSample is not a real-time DAW, VST/AU host, cloud service or hardware audio driver. Rendering is offline. No background audio capture, network telemetry or implicit native-library loading is part of the audio pipeline.

## Build the workstation

- Seeded procedural stereo generation across 14 documented hip-hop and adjacent profiles.
- Golden-era sample-crate reassembly, weighted drum voicing and deterministic variations.
- Bounded PCM16 WAV import/export, four-slice placement and semitone resampling.
- Offline DSP graph routing with bounded wet/feedback, RMS matching and sample-peak guard.
- Ventu Audio Script (.vas): bounded source programs compiled into transactional offline DSP chains.
- Versioned ventusample.pack.v1 and v2 manifests for explicit pack exchange.
- Optional Qt 6 Widgets workstation; desktop compilation depends on Qt SDK availability.

## Architecture & data flow

<p align="center"><img src="assets/readme/workflow.svg" alt="VentuSample offline workflow from seeded inputs through generator and DSP to WAV assets and a versioned manifest" width="100%"></p>


~~~mermaid
flowchart LR
  P["Seed / profile / parameters"] --> G["Deterministic generator"]
  G --> D["Offline C11 DSP layer"]
  D --> X["C++20 audio core"]
  X --> W["PCM16 WAV assets"]
  X --> M["Versioned pack manifest"]
  Q["Optional Qt 6 UI"] --> P
~~~

The generator sends seeded settings through the offline DSP core into bounded WAV assets and a versioned pack manifest. The optional Qt interface configures inputs; it does not turn the engine into a real-time audio host.

## Requirements

CMake 3.21+, a C++20 compiler and a C compiler for the C11 DSP layer. Qt 6 Widgets is optional for the desktop app; the portable core and tests can be built without Qt. Ninja is recommended on Linux.

## Build

~~~sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DVENTU_BUILD_DESKTOP=ON -DVENTU_BUILD_TESTS=ON
cmake --build build --parallel 2
ctest --test-dir build --output-on-failure
~~~

Build the portable core without Qt:

~~~sh
cmake -S . -B build-core -DCMAKE_BUILD_TYPE=Release -DVENTU_BUILD_DESKTOP=OFF -DVENTU_BUILD_TESTS=ON
cmake --build build-core --parallel
ctest --test-dir build-core --output-on-failure
~~~

The desktop target is generated when Qt 6 Widgets is found; otherwise use the portable core build.

## Explore the sound engine

[Features](docs/FEATURES.md) · [CRATE production suite](docs/CRATE_PRODUCTION_SUITE.md) · [Hip-hop preset crate](examples/hip-hop-presets/README.md) · [Architecture](docs/ARCHITECTURE.md) · [Quantum Audio Engine](docs/QUANTUM_AUDIO_ENGINE.md) · [MIDI and resampling](docs/MIDI_AND_RESAMPLING.md) · [Plugins](docs/PLUGINS.md) · [Documentation index](docs/README.md)

| Surface | Contract | Boundary |
|---|---|---|
| Presets | `ventusample.preset.v1` | Schema-validated settings |
| Pack exchange | `ventusample.pack.v1 / v2` | JSON manifest plus WAV assets |
| Audio output | `RIFF PCM16 stereo WAV` | Bounded local file output with peak/RMS metadata |
| Plugin layer | Native offline DSP graph | No real-time VST/AU hosting |
| Audio scripting | Ventu Audio Script v1 (.vas) | Declarative offline DSP-chain plans; no general-purpose runtime |

## Engineering and verification

Build the portable core and run its registered tests with the [CMake commands above](#build-the-workstation). CMake owns the target graph, options and CTest registration. The [engineering governance standard](docs/ENGINEERING_GOVERNANCE_V1.md), [ADRs](docs/adr/README.md) and [mathematical traceability index](math/README.md) define core/DSP/UI ownership and numeric evidence. The optional Qt build is verified separately from the core-only configuration.

## The creative contract

Deterministic inputs. Bounded processing. Explicit file formats. Offline rendering. No hidden capture, implicit device control or background network behavior.

Read [CONTRIBUTING.md](CONTRIBUTING.md) before changing the engine or pack formats. VentuSample is distributed under the [Apache-2.0 License](LICENSE).
