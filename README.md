# VentuSample
<p align="center"><img src="assets/ivan-vhs-brand.svg" alt="Ivan-VHS engineering portfolio — VentuSample" width="100%"></p>

[Ivan-VHS brand standard](https://github.com/Ivan-VHS/Reaper/blob/main/docs/IVAN_VHS_BRAND_STANDARD_V1.md)

## What VentuSample generates

## Create and shape audio

The offline media-preservation utility exposes one `preserve_media()` workflow for content-addressed copying, atomic manifest writing and optional fixity verification; source roots are protected from output writes. See [Unified media preservation workflow](docs/UNIFIED_MEDIA_PRESERVATION.md).

## Desktop application

The WAV input contract is bounded: mono or stereo PCM16, 8–192 kHz, up to 128 MiB and 20 million frames. See the [feature matrix](docs/FEATURES.md) for the current supported surface.

## Build the workstation

**Requirements:** CMake 3.21+, a C++20 compiler and a C compiler for the C11 DSP layer. Qt 6 Widgets is optional. Ninja is recommended on Linux.

## Production workflow

A generation session combines a seed, a style profile and bounded parameters. The engine renders local audio buffers and exports audio files with versioned metadata.

- Generate melody, drum, bass and phrase-level variations.
- Import bounded PCM16 WAV material and split a source into four slices.
- Resample slices by semitone with explicit pitch/speed coupling.
- Apply offline filters, saturation, compression and seeded effects routing.
- Analyze peak, RMS, crest and gated integrated loudness.
- Export PCM16 WAV assets and a pack manifest.
- Persist versioned creative-session and preset data.

The CRATE production workflow organizes work into Crate, Chop, Pocket, Drum, Loop, Arrangement, Texture, Beat Routing, Mix and Print.

## Musical timebase and composition structure

Ventu now includes a portable C++20 musical-coordinate module with 960 ticks per quarter note, bounded variable-tempo maps, time-signature changes, named section markers and bidirectional tick/frame conversion. It supports long-form arrangement planning without forcing a composition into one BPM or one meter. Empty maps retain the existing fixed-tempo/fixed-meter fallback.

The native Qt workstation exposes local load/save/reset actions under **Композиция** for a versioned `ventusample.arrangement-timebase.v1` document. The store saves and reloads fallback timing, tempo map, meter map and named section markers with strict validation and atomic Qt file commits. It does not yet contain tracks, clips or media references; the existing generator still renders at its single BPM setting. This is a reusable timing contract, not a claim that the current desktop exposes a full arrangement editor, automatic transcription or tempo detection. The existing offline renderer and frame-based audio paths retain their current behavior until a separately tested integration connects them to this timebase.

## Audio and file contracts

| Area | Current contract |
|---|---|
| Input WAV | PCM16, mono or stereo, 8–192 kHz, up to 128 MiB and 20 million frames |
| Chopping | Four slices; semitone resampling from -12 to +12 |
| Variation | Explicit or derived seeds; phrase turns every four bars |
| Timing | Shared swing, snare offset and bounded micro-humanization |
| Processing | Offline filters, saturation and linked-stereo bus compression |
| Export | PCM16 WAV plus pack manifest v2 |
| Analysis | Peak, RMS, crest and gated integrated LUFS |
| Presets | Versioned ventusample.preset.v1 JSON contract |

Integrated LUFS is reported for files at least 400 ms long. The mastering pass does not impose a loudness target or claim EBU R128 programme compliance. Procedural profiles are original parameter patterns, not artist or recording emulations.

## Included starter profiles

| Preset | Starting profile |
|---|---|
| east-coast-pocket-93.json | 93 BPM, 58% swing |
| boom-bap-crate-88.json | 88 BPM, 62% swing |
| g-unit-knock-93.json | 93 BPM, 56% swing |
| golden-era-chop-90.json | 90 BPM, 60% swing |

Presets contain parameter recipes. They do not include audio files or third-party samples.

## Architecture

~~~text
seed + profile + bounded parameters
                 |
                 v
        generator and session model
                 |
                 v
       C11 DSP primitives + C++20 core
                 |
           offline rendering
                 |
          +------+------+
          v             v
       analysis    effects routing
          +------+------+
                 v
          PCM16 WAV + manifest
~~~

## Current application boundary

The Qt 6 workstation exposes offline generation, source-sample controls, MIDI export, preset slots, audio-suite dialogs, stochastic routing, plug-in management, output files and generation diagnostics.

The current audio contract is offline rendering. This README does not claim a real-time DAW engine, live recording path, VST/AU host, cloud service or hardware audio driver. A future multitrack or real-time workflow must be documented only after transport, track processing, device lifecycle and verification exist in the repository.

## Requirements

- CMake 3.21 or newer.
- C11 and C++20 compilers.
- Git.
- Qt 6 Widgets for the optional desktop target.

## Build the portable core

This configuration does not require Qt:

~~~sh
cmake -S . -B build-core -DCMAKE_BUILD_TYPE=Release -DVENTU_BUILD_DESKTOP=OFF -DVENTU_BUILD_TESTS=ON
cmake --build build-core --parallel
ctest --test-dir build-core --output-on-failure
~~~

## Build the Qt workstation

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

VentuSample is distributed under [Apache-2.0](LICENSE).

## Sovereign repository operations

This repository follows the [IVHS Triad 22 color system](design-system/IVHS_COLOR_SYSTEM_V1.md). Validate the canonical 22-color token contract with `python design-system/validate_palette.py`.

## Governance: approvals, amounts and language choice

See [the approval, amounts and language policy](docs/APPROVAL_BUDGET_LANGUAGE_POLICY_V1.md) and [its machine-readable profile](governance/approval-policy.v1.json). C, C++ and C# are accepted by module ownership and target constraints; no blanket migration is required. Non-zero spending remains blocked until currency, budget and approval bands are configured. Policy files do not replace verified GitHub Rulesets or CI enforcement.
