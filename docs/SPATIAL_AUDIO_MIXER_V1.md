# Ventu Spatial Audio Mixer v1

**Target:** `ventusample_spatial_audio`  
**Language:** C++20  
**Mode:** deterministic input traversal, offline processing, caller-owned output  
**Status:** initial stereo spatial mixer implementation

## Contract

The mixer combines up to 128 mono voices into an interleaved stereo buffer. Each voice has a position, gain, reference distance, maximum distance, rolloff and enabled flag. The listener supplies a position and right-axis vector. Equal-power panning derives left/right gains from the normalized projection on that axis. Distance attenuation is bounded inverse-distance rolloff.

Input sample values are finite and bounded to [-16, 16]. Output is saturated to [-1, 1]. Short voices are zero-padded and longer voices are truncated. The output buffer must have exactly two samples per requested frame. All input and size checks complete before the output is changed.

## Ownership and limits

- No memory allocation or hidden thread creation.
- No sound-device open, OS priority change, live capture, DMA, or driver access.
- No claim of realtime safety, spatial reverb, occlusion, HRTF, Doppler, or multichannel output.
- This is an offline audio primitive, not an OS audio backend.
- Pytyliki owns future target-native audio transport mechanisms; VentuSample preserves the existing C++20 DSP domain exception until measured parity permits migration.

## Build and test

```sh
cmake -S . -B build-core -DVENTU_BUILD_DESKTOP=OFF -DVENTU_BUILD_TESTS=ON
cmake --build build-core --target ventusample_spatial_audio_tests --parallel
ctest --test-dir build-core -R ventusample-spatial-audio-v1 --output-on-failure
```
