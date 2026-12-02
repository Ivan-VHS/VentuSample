![Ivan-VHS / VentuSample](assets/ivan-vhs-brand.svg)

# VentuSample

**From seed to sound. Every choice stays yours.**

VentuSample is an offline procedural sample workstation for beatmakers, sample creators and sound designers. Seeded generation, production profiles, bounded WAV editing, semitone resampling and offline DSP turn a defined parameter set into repeatable stereo PCM16 WAV assets and versioned sample packs.

**Best for:** producers who want controllable starting material and reproducible variations—not a live DAW or an automatic genre-recognition service.

**Signature workflow:** `Seed → Shape → Render`

- Generate repeatable material from explicit seeds, parameters and style profiles.
- Chop, resample and process audio offline with bounded signal paths.
- Export inspectable WAV packs with versioned manifests; imported source rights remain your responsibility.

[Feature overview](docs/FEATURES.md) · [Hip-hop preset crate](examples/hip-hop-presets/README.md) · [Architecture](docs/ARCHITECTURE.md) · [Engineering governance](docs/ENGINEERING_GOVERNANCE_V1.md) · [Source and licensing](docs/SOURCE_INTEGRATION.md)

[English](README.md) · [Українська](README.uk.md) · [Русский](README.ru.md) · [简体中文](README.zh-CN.md)

---

## Implementation status and evidence

The current project contract marks seeded procedural generation (14 built-in style profiles), bounded PCM16 stereo WAV import/export, four-slice placement, semitone resampling, reproducible variations, versioned Reaper pack exchange and offline DSP routing as implemented.

The Qt 6 desktop target and genre-contract v1 are `PARTIAL`. The desktop source and target exist, but the GUI build remains separately gated by Qt availability and passing desktop CI. Genre envelopes provide deterministic compliance scoring and opt-in strict render validation; they do not perform automatic genre recognition. Rendering remains offline.

| Area | Status | Boundary |
|---|---|---|
| Seeded generation, PCM16 WAV workflow, pack exchange and offline DSP graph | `DONE` | Bounded offline rendering |
| Qt 6 Widgets desktop and genre-contract v1 | `PARTIAL` | Desktop build gate and advisory/opt-in genre validation |
| Real-time DAW, VST/AU hosting and automatic genre recognition | Out of scope / not shipped | No realtime host or recognition engine is claimed |

`DONE` requires shipped code and relevant verification. `PARTIAL` means only the stated slice is delivered. `STUB` means placeholder behavior, `MISSING` means absent, and `DEPRECATED` means superseded. See the [feature matrix](docs/FEATURES.md) and [architecture](docs/ARCHITECTURE.md).

## From an idea to a finished sample

- **Seeded generation.** Create deterministic stereo material from parameters and documented sound profiles, including hip-hop and adjacent styles.
- **Crate-inspired construction.** Reassemble golden-era sample textures, shape weighted drum voicing and create controlled variations.
- **Hands-on sample editing.** Import and export bounded PCM16 WAV assets, place four slices and resample by semitone.
- **Offline DSP.** Route processing through a graph with bounded wet and feedback levels, RMS matching and a sample-peak guard.
- **Portable sound packs.** Exchange versioned manifests and WAV assets through the ventusample.pack formats.
- **Optional desktop workflow.** Use a Qt 6 Widgets application when the Qt SDK is available, or build the portable core without it.

## Sound design with a predictable signal path

A seed, profile and parameter set feed the deterministic generator. The C11 DSP layer and C++20 core shape the result, then write bounded PCM16 WAV assets and a versioned pack manifest. The desktop interface configures the process; it does not turn the engine into a real-time audio host.

VentuSample is not a real-time DAW, VST/AU host, cloud service or hardware audio driver. Rendering is offline. No background audio capture, network telemetry or implicit native-library loading is part of the audio pipeline.

## Build the workstation

**Requirements:** CMake 3.21+, a C++20 compiler and a C compiler for the C11 DSP layer. Qt 6 Widgets is optional. Ninja is recommended on Linux.

~~~sh
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DVENTU_BUILD_DESKTOP=ON -DVENTU_BUILD_TESTS=ON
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

[Features](docs/FEATURES.md) · [Sound Truth Duties v1](docs/SOUND_TRUTH_DUTIES_V1.md) · [CRATE production suite](docs/CRATE_PRODUCTION_SUITE.md) · [Hip-hop preset crate](examples/hip-hop-presets/README.md) · [Architecture](docs/ARCHITECTURE.md) · [Quantum Audio Engine](docs/QUANTUM_AUDIO_ENGINE.md) · [MIDI and resampling](docs/MIDI_AND_RESAMPLING.md) · [Plugins](docs/PLUGINS.md) · [Documentation index](docs/README.md)

For formats and extension points, see [source integration and licensing](docs/SOURCE_INTEGRATION.md).

## Engineering and verification

Build the portable core and run its registered tests with the [CMake commands above](#build-the-workstation). CMake owns the target graph, options and CTest registration. The [engineering governance standard](docs/ENGINEERING_GOVERNANCE_V1.md), [ADRs](docs/adr/README.md) and [mathematical traceability index](math/README.md) define core/DSP/UI ownership and numeric evidence. The optional Qt build is verified separately from the core-only configuration.

## The creative contract

Deterministic inputs. Bounded processing. Explicit file formats. Offline rendering. No hidden capture, implicit device control or background network behavior.

Read [CONTRIBUTING.md](CONTRIBUTING.md) before changing the engine or pack formats. VentuSample is distributed under the [Apache-2.0 License](LICENSE).

