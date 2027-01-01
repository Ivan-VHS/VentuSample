# VentuSample Game Audio Runtime v1

**Owner:** VentuSample  
**Public C ABI:** `include/ventusample/game_audio.h`  
**Schema:** `ventusample.game-audio/v1`  
**Implementation:** C11, bounded, caller-owned storage  
**Runtime boundary:** decoded PCM playback; no device or operating-system ownership

## Purpose

This module is the single game-audio voice provider for products in the Ivan-VHS portfolio. HopeYouRise owns gameplay cue policy and emits validated events; VentuSample owns PCM voice mixing, bus state, sample-rate conversion, and output-buffer rendering. A trusted host remains responsible for opening the physical audio device and submitting the rendered block.

This is a focused runtime component inside VentuSample, not a second DAW/session engine. It reuses the same product ownership boundary as the workstation and remains independent of Reaper and the HopeYouRise simulation.

## Bounded runtime contract

- 64 preallocated voice slots and 8 buses.
- 256-command single-producer/single-consumer queue.
- Caller-owned engine storage; initialization performs no heap allocation.
- Interleaved float output, mono or stereo source clips, sample rates from 8 kHz through 192 kHz.
- Bounded render blocks up to 2,048 frames.
- Per-voice pitch, gain and pan; looping and one-shot playback; stop ramps.
- Per-bus gain, mute and solo; master gain, low-pass, saturation and sample-rate character profiles.
- Atomic statistics for rendered frames, started voices, dropped/invalid commands and pending queue depth.

The producer must serialize control calls to one thread. The render function is the sole consumer. Clips are borrowed immutable buffers: their memory must remain valid until every voice using them has stopped and no queued play command can reference them. The render entry point performs no allocation, blocking lock, filesystem access or device I/O.

## Integration

1. HopeYouRise validates a gameplay cue against its versioned Reaper policy.
2. The host maps the cue's approved asset handle to a decoded, immutable PCM buffer owned by the host/content layer.
3. The host submits a bounded play/stop/voice/bus command through this API.
4. The audio callback calls `ventu_game_audio_render_f32` into its preallocated output buffer.
5. The host converts or submits the buffer to its device provider.

The engine never mutates gameplay state. Audio queue saturation is reported as a bounded status and telemetry counter; it must not stall or roll back simulation.

## Build and test

The library is built by the native VentuSample CMake configuration. Its dedicated CTest target is `ventusample-game-audio-runtime`.

```sh
cmake -S . -B build/native -DVENTU_BUILD_DESKTOP=OFF -DVENTU_BUILD_TESTS=ON
cmake --build build/native --target ventusample_game_audio_runtime_tests
ctest --test-dir build/native -R ventusample-game-audio-runtime --output-on-failure
```

## Qualification boundary

Passing unit tests qualifies the deterministic API behavior and bounded buffer contract; it does not certify a particular operating-system audio backend, end-to-end latency, or hard real-time scheduling. The external host must separately qualify device negotiation, callback deadlines, underruns/xruns and output conversion.
