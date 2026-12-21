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

VentuSample is distributed under [Apache-2.0](LICENSE).

## Sovereign repository operations

See [Sovereign repository operations](.ivhs/README.md) for origin auditing, verified offline Git bundles, guarded internal mirroring, and Forgejo migration procedures.
