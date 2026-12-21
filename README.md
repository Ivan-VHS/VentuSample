# VentuSample — Offline Audio and Sample Workstation

**Turn an idea into a repeatable sample, loop or beat pack.**

VentuSample is a procedural audio-generation and offline-processing workstation. Its C++20 core and C11 DSP layer create and process audio from explicit settings, presets and seeds. The optional Qt 6 desktop interface gives you a place to configure creative sessions; rendering still happens offline and produces files you can inspect, reuse and share.

[Quick start](#build-the-workstation) · [Feature matrix](docs/FEATURES.md) · [CRATE production workflow](docs/CRATE_PRODUCTION_SUITE.md) · [Hip-hop preset crate](examples/hip-hop-presets/README.md) · [Architecture](docs/ARCHITECTURE.md) · [Documentation](docs/README.md) · [Українська](README.uk.md) · [Русский](README.ru.md) · [简体中文](README.zh-CN.md)

## Create and shape audio

- **Generate from a seed.** Recreate supported renders from the same seed, parameters and one of 14 documented procedural style profiles.
- **Build a groove.** Generate loops, melody, drums, bass and one-shot kits with shared timing and controlled variation.
- **Set the pocket.** The documented CRATE workflow supports 60–190 BPM, swing from 50–68% and a configurable snare offset within its bounded range.
- **Chop source material.** Import bounded mono/stereo PCM16 WAV, place four slices and resample in semitone steps up to ±12.
- **Process offline.** Build deterministic DSP routes with bounded wet/feedback, RMS control, filtering, saturation, linked stereo compression and sample-peak protection.
- **Measure the result.** Inspect peak, RMS, crest factor and supported integrated-LUFS measurements. Integrated LUFS is reported only for outputs at least 400 ms long.
- **Export portable packs.** Print PCM16 WAV files with versioned ventusample.pack manifests and associated metadata.
- **Use the CRATE workflow.** Move through crate inspection, chopping, pocket design, drums, loops, arrangement, texture, routing, mix and export.

The WAV input contract is bounded: mono or stereo PCM16, 8–192 kHz, up to 128 MiB and 20 million frames. See the [feature matrix](docs/FEATURES.md) for the current supported surface.

## Build the workstation

**Requirements:** CMake 3.21+, a C++20 compiler and a C compiler for the C11 DSP layer. Qt 6 Widgets is optional. Ninja is recommended on Linux.

### Build the Qt desktop application when Qt 6 is available

~~~sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DVENTU_BUILD_DESKTOP=ON -DVENTU_BUILD_TESTS=ON
cmake --build build --parallel 2
ctest --test-dir build --output-on-failure
~~~

### Build the portable core without Qt

~~~sh
cmake -S . -B build-core -DCMAKE_BUILD_TYPE=Release -DVENTU_BUILD_DESKTOP=OFF -DVENTU_BUILD_TESTS=ON
cmake --build build-core --parallel
ctest --test-dir build-core --output-on-failure
~~~

The desktop target is registered when Qt 6 Widgets is available. Without Qt, use the portable core build.

## What the current workflow does not claim

VentuSample is not a real-time DAW, VST/AU plug-in host, cloud audio service or hardware audio driver. It does not provide live recording, monitoring or device routing. The documented mastering analysis is bounded and does not apply loudness targets or certify EBU R128 programme compliance. A full song timeline, automatic transient slicing and dedicated multi-stem export are not implied by the current feature set.

Ventu Audio Script (.vas) is a bounded source format for describing supported offline DSP plans; it is not a general-purpose programming language or a real-time callback environment.

## Interface identity

VentuSample's desktop presentation follows **MORA**, the shared Ivan-VHS design system. The ecosystem's canonical theme names are **MORA Light** and **MORA Dark**. Theme changes affect the workstation presentation, not the audio signal, render settings or exported media.

## Further reading

[CRATE production suite](docs/CRATE_PRODUCTION_SUITE.md) · [Creative Session](docs/VENTUSAMPLE_CREATIVE_SESSION_V1.md) · [Quantum Audio Engine](docs/QUANTUM_AUDIO_ENGINE.md) · [MIDI and resampling](docs/MIDI_AND_RESAMPLING.md) · [Plugins](docs/PLUGINS.md) · [Source integration](docs/SOURCE_INTEGRATION.md)

Read [CONTRIBUTING.md](CONTRIBUTING.md) before submitting changes. VentuSample is distributed under the [Apache-2.0 License](LICENSE).
