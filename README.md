![Ivan-VHS / VentuSample](assets/ivan-vhs-brand.svg)

# VentuSample

**From seed to sound. Every render is reproducible.**

VentuSample is an offline sample-making workstation for beatmakers and sound designers. A seed, a sound profile and explicit parameters drive deterministic generation, sample editing and DSP. The result is bounded stereo PCM16 WAV material with a versioned pack manifest—not a live audio session.

**For:** producers who want controllable starting material, repeatable variations and portable sample packs.

**Core loop:** `Seed → Shape → Render`

[Quick start](#build-the-workstation) · [Feature matrix](docs/FEATURES.md) · [Creative Session](docs/VENTUSAMPLE_CREATIVE_SESSION_V1.md) · [Hip-hop preset crate](examples/hip-hop-presets/README.md) · [CRATE production suite](docs/CRATE_PRODUCTION_SUITE.md) · [Architecture](docs/ARCHITECTURE.md)

[English](README.md) · [Русский](README.ru.md) · [Українська](README.uk.md) · [简体中文](README.zh-CN.md)

---

## Make samples with control

- **Generate from a seed.** Recreate a render from explicit seeds, parameters and one of 14 built-in procedural style profiles.
- **Shape source material.** Import bounded mono/stereo PCM16 WAV, place four slices and resample by semitone.
- **Build a groove.** Combine loops, melody, drums and bass with shared timing, swing and controlled variation.
- **Process offline.** Route audio through bounded DSP graphs with explicit wet/feedback limits, RMS control and sample-peak protection.
- **Print portable packs.** Export PCM16 WAV assets and versioned manifests; preserve metrics and source metadata.
- **Preserve creative intent.** The Creative Session v1 model records deterministic seed/preset/timing, source hashes/licence IDs and ordered operations; automatic generator capture and UI persistence remain pending.
- **Work from a desktop or core build.** The Qt 6 Widgets interface is optional; the portable engine can be built without it.

Original procedural profiles are patterns and sound-design starting points—not artist or recording emulations.

## Implementation status

| Area | Status | Boundary |
|---|---|---|
| Seeded generation, bounded PCM16 WAV workflow, four-slice editing, semitone resampling, pack exchange and offline DSP | `DONE` | Offline rendering |
| Qt 6 Widgets desktop target and genre-contract v1 | `PARTIAL` | Desktop build is gated by Qt/CI; genre checks are advisory or opt-in |
| Real-time DAW, VST/AU hosting, live audio capture and automatic genre recognition | Not shipped | Not part of the current engine |

The genre envelope scores declared constraints; it does not identify a genre automatically. Offline mastering is opt-in and does not claim LUFS/EBU R128 compliance. See the [feature matrix](docs/FEATURES.md) and [mastering signal path](docs/MASTERING.md).

## Build the workstation

Requirements: CMake 3.21+, a C++20 compiler and a C compiler for the C11 DSP layer. Qt 6 Widgets is optional.

Build with the desktop target when Qt is available:

```sh
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DVENTU_BUILD_DESKTOP=ON -DVENTU_BUILD_TESTS=ON
cmake --build build --parallel 2
ctest --test-dir build --output-on-failure
```

Build the portable core without Qt:

```sh
cmake -S . -B build-core -DCMAKE_BUILD_TYPE=Release -DVENTU_BUILD_DESKTOP=OFF -DVENTU_BUILD_TESTS=ON
cmake --build build-core --parallel
ctest --test-dir build-core --output-on-failure
```

## The signal path

`Seed + Profile + Parameters → Generator → C11 DSP / C++20 Core → PCM16 WAV + Pack Manifest`

Rendering is offline. The desktop configures and inspects the workflow; it does not make VentuSample a real-time host. The audio pipeline does not perform background capture, network telemetry or implicit native-library loading.

## FAQ

**Is VentuSample a DAW or VST/AU host?** No. It generates, edits and processes audio offline.

**Can I reproduce a render?** The generator uses explicit seeds and parameters so the same defined input can reproduce the corresponding generated material.

**Does genre validation recognize music automatically?** No. The genre contract scores declared constraints and can be used for advisory or opt-in strict validation.

**Can I use third-party samples?** You are responsible for having the rights to every imported source. See [source integration and licensing](docs/SOURCE_INTEGRATION.md).

## Explore and contribute

Browse the [feature matrix](docs/FEATURES.md), [sound truth duties](docs/SOUND_TRUTH_DUTIES_V1.md), [hip-hop preset crate](examples/hip-hop-presets/README.md), [Quantum Audio Engine](docs/QUANTUM_AUDIO_ENGINE.md), [MIDI and resampling](docs/MIDI_AND_RESAMPLING.md) and [documentation index](docs/README.md).

Read [CONTRIBUTING.md](CONTRIBUTING.md) before changing the engine or pack formats. VentuSample is distributed under the [Apache-2.0 License](LICENSE).

**Creative contract:** deterministic inputs, bounded processing, explicit formats, offline rendering.
