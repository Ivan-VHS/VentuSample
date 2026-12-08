# Ventu DAW Engine v1

**Status:** DAW engine foundation implemented. This document does not claim that VST3 hosting or every DAW subsystem is complete.

## Implemented native contracts

- Project tempo, meter and bounded track identities.
- Audio clips with non-destructive take lists and active-take selection.
- Frame-based arrangement, transport, and bounded stereo-float rendering.
- Channel gain, pan, mute, solo, master trim, bus outputs and pre/post-fader sends.
- Ordered stereo insert-processor chains on audio tracks and the master bus. Processor preparation is off-thread; processing receives preallocated planar float blocks in the real-time render path. Declared track/master latency and tail are reported.
- Gain and pan automation with frame-based interpolation.
- Audio-track record arming and bounded preallocated stereo input capture, finalized as a reusable take.
- Project validation for IDs, source ranges, sample rates, automation, routing targets, feedback cycles and numeric limits.
- Per-track peak/RMS and master peak/RMS snapshots.
- Offline project bounce through the same mixer graph, followed by Ventu’s existing linked-channel true-peak mastering processor and PCM16 WAV export.

The standalone target has no Qt dependency. Legacy generator behavior, presets and PCM pack formats remain separate.

## Real-time boundary

AudioEngine::prepare performs graph validation, routing sort and scratch-buffer allocation on the edit thread. AudioEngine::renderBlock performs bounded block processing without heap allocation, mutexes, filesystem access or UI calls. Stop the device callback before prepare, release, seek, project edits or destruction. Input capture writes to capacity allocated by beginRecording; stop and join the input callback before finishRecording.

This is an allocation-free callback contract, not hard-real-time certification. Device integration, deadline stress tests, xrun monitoring and sanitizer instrumentation remain separate qualification work.

## Explicit remaining DAW work

This module does not yet provide:
- Qt audio-device input/output, device selection or low-latency monitoring.
- VST3 module discovery, instantiation, processing, host automation or editor embedding.
- MIDI event scheduling, instrument hosting, piano roll or MIDI recording.
- VST3-specific module loading, controller/state/parameter automation and editor embedding; sidechain processing and plug-in delay compensation. The generic realtime insert interface is ready for an adapter but is not a VST3 host.
- Project file serialization/recovery, undo/redo, waveform UI, clip editing or a complete timeline/mixer GUI.
- Real-time master insert chain, multiband mastering, loudness-target workflow or final deliverable profiles. Offline DAW bounces can use the existing linked true-peak mastering pass; this is an offline print stage, not a live master insert.

These features must be connected to the shared graph rather than represented by metadata-only plugin manifests. The Steinberg SDK remains an explicit optional dependency; the existing workflow PluginManager does not load arbitrary native binaries.

## Verification

\`\`\`sh
cmake -S . -B build-core -DVENTU_BUILD_DESKTOP=OFF -DVENTU_BUILD_TESTS=ON
cmake --build build-core --parallel
ctest --test-dir build-core --output-on-failure
\`\`\`
