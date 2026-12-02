# VentuSample


## 🧸 Kids’ Corner

**What is this?** VentuSample is a small sound workshop. It creates audio samples from settings and processes them on your computer without needing a live audio engine.

**How do I use it?** Start with **Build and try** above and follow the documented steps. Keep the seed and settings when you want to make the same result again.

**Remember:** This is an offline sample maker, not a real-time DAW, plugin host or hardware audio driver. A preset is a recipe, not a recording.

[Feature overview](docs/FEATURES.md) · [Hip-hop preset crate](examples/hip-hop-presets/README.md) · [Architecture](docs/ARCHITECTURE.md) · [Engineering governance](docs/ENGINEERING_GOVERNANCE_V1.md) · [Source and licensing](docs/SOURCE_INTEGRATION.md)

[English](README.md) · [Українська](README.uk.md) · [Русский](README.ru.md) · [简体中文](README.zh-CN.md)

## From an idea to a finished sample

- **Seeded generation.** Create deterministic stereo material from parameters and documented sound profiles, including hip-hop and adjacent styles. Six independent seed domains keep pattern, pitch, envelope, noise, modulation and timing draws isolated.
- **Crate-inspired construction.** Reassemble golden-era sample textures, shape weighted drum voicing and create controlled variations.
- **Hands-on sample editing.** Import and export bounded PCM16 WAV assets, place four slices and resample by semitone.
- **Offline DSP.** Route processing through a graph with bounded wet and feedback levels, RMS matching and a sample-peak guard.
- **Portable sound packs.** Exchange versioned manifests and WAV assets through the ventusample.pack formats.
- **Optional desktop workflow.** Use a Qt 6 Widgets application when the Qt SDK is available, or build the portable core without it.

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
