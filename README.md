# VentuSample: Native Hip-Hop Sample and Music Workstation

**Design a sound. Fix the inputs. Render it offline. Reproduce the result.**

VentuSample is a deterministic sample-generation and offline audio-processing workstation. A seed, profile and parameter set drive a native C11 DSP layer and C++20 audio core; the engine produces bounded PCM16 WAV assets and versioned pack manifests. An optional Qt 6 desktop interface configures the workflow without turning the engine into a real-time audio host.

[Build and try](#build-and-verify) · [Feature matrix](docs/FEATURES.md) · [Architecture](docs/ARCHITECTURE.md) · [Creative Session](docs/VENTUSAMPLE_CREATIVE_SESSION_V1.md) · [CRATE production suite](docs/CRATE_PRODUCTION_SUITE.md) · [Preset crate](examples/hip-hop-presets/README.md) · [Documentation index](docs/README.md)

## What it does

- **Generate repeatable material.** Seeded parameters and built-in procedural profiles make supported renders reproducible.
- **Shape source audio.** Import bounded mono/stereo PCM16 WAV, define slices and resample by semitone.
- **Build grooves.** Combine loops, melody, drums and bass with shared timing, swing and controlled variation.
- **Process offline.** Route audio through bounded DSP graphs with explicit wet/feedback limits, RMS control and sample-peak protection.
- **Export portable assets.** Write PCM16 WAV files with versioned manifests, metrics and source metadata.
- **Describe a creative session.** The Creative Session v1 model records seed, preset, timing, source hashes/licence identifiers and ordered operations. Automatic capture and UI persistence remain separate implementation work.
- **Use the desktop optionally.** The Qt 6 Widgets application is optional; the portable core can be built without Qt.

## Formats and execution boundary

| Surface | Contract | Boundary |
|---|---|---|
| Presets | `ventusample.preset.v1` | Schema-validated settings |
| Pack exchange | `ventusample.pack.v1` / `v2` | JSON manifest and WAV assets |
| Rendered audio | RIFF PCM16 stereo WAV | Bounded local file output with peak/RMS metadata |
| Audio scripting | Ventu Audio Script v1 (`.vas`) | Declarative offline DSP-chain plans, not a general-purpose runtime |
| Plugin layer | Native offline DSP graph | No real-time VST/AU hosting |

VentuSample is not a DAW, real-time audio engine, VST/AU host, cloud renderer or hardware audio driver. It does not capture background audio, implicitly control devices or send background network telemetry.

## Build and verify

**Requirements:** CMake 3.21+, a C++20 compiler and a C compiler for the C11 DSP layer. Qt 6 Widgets is optional. Ninja is recommended on Linux.

Build the desktop when Qt 6 is available:

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DVENTU_BUILD_DESKTOP=ON -DVENTU_BUILD_TESTS=ON
cmake --build build --parallel 2
ctest --test-dir build --output-on-failure
```

Build the portable core without Qt:

```sh
cmake -S . -B build-core -DCMAKE_BUILD_TYPE=Release -DVENTU_BUILD_DESKTOP=OFF -DVENTU_BUILD_TESTS=ON
cmake --build build-core --parallel
ctest --test-dir build-core --output-on-failure
```

The desktop target is generated only when Qt 6 Widgets is found. The core-only build is the portable baseline. Follow [CONTRIBUTING.md](CONTRIBUTING.md) for the canonical development workflow.

## VentuSample Studio UI

The image is a captured view of the VentuSample Studio interface. The workflow visual is a supporting diagram; it does not imply real-time playback or external plugin hosting.

![VentuSample Studio UI screenshot](assets/screenshots/ventusample-studio.png)

![VentuSample offline production workflow](assets/readme/workflow.svg)

## Architecture and evidence

The processing path is explicit:

```text
Seed + profile + parameters
          |
          v
Deterministic generator
          |
          v
Offline C11 DSP layer
          |
          v
C++20 audio core
          |
          +------> PCM16 WAV assets
          |
          +------> Versioned pack manifest
```

The optional Qt interface configures inputs and presents results; it does not own the render semantics. The [architecture](docs/ARCHITECTURE.md), [feature matrix](docs/FEATURES.md), [ADRs](docs/adr/README.md) and [mathematical traceability index](math/README.md) define ownership, formats and numeric evidence.

## Explore the engine

- [CRATE production suite](docs/CRATE_PRODUCTION_SUITE.md) — bounded production workflow.
- [Hip-hop preset crate](examples/hip-hop-presets/README.md) — deterministic starting points for sample generation.
- [MIDI and resampling](docs/MIDI_AND_RESAMPLING.md) — timing and pitch treatment.
- [Plugins](docs/PLUGINS.md) — offline DSP extension boundary.
- [Quantum Audio Engine](docs/QUANTUM_AUDIO_ENGINE.md) — research and implementation status.

Read [CONTRIBUTING.md](CONTRIBUTING.md) before changing the engine, DSP graph or pack formats. VentuSample is distributed under the [Apache-2.0 License](LICENSE).

**Deterministic inputs. Bounded processing. Explicit formats. Offline rendering.**
