# Generation Intelligence v1

## What is implemented

Generation Intelligence is a deterministic, local-first candidate-search and evidence layer around VentuSample's existing generator. It is designed to run on an offline worker, not on an audio-device or render callback.

A request can evaluate between one and eight seeded variations. Each candidate is rendered through the existing Ventu generator, analysed with the sample-quality gate, scored against an explicit production profile, and released from memory. The result retains measurements and the selected variation, not eight full PCM buffers. The selected variation can be re-rendered exactly with renderRecommendedCandidate.

The feature is also registered as a built-in Generation Intelligence module in VentuSample's plugin manager. It appears alongside the existing native modules and can be run against the active generator settings. When a local source WAV is configured, the plugin uses it for reference analysis and source-chop rendering without changing or uploading the source.

The score is explainable and configurable:

- technical score from the existing sample-quality gate;
- crest-factor fit for controlled punch and headroom;
- attack-window/body ratio fit;
- combined sub/low-band energy fit;
- stereo-correlation fit, with mono or unavailable stereo evidence treated neutrally.

A passing quality-gate candidate is preferred over a higher-scoring candidate that fails the gate. If none passes, the best measured result is returned as advisory evidence and is not labelled a successful quality pass. Search bounds, score weights, target values, source parameters and optional reference conditioning are validated before rendering.

Optional reference conditioning uses VentuSample's existing offline tempo, key, groove and spectral analysis. Reference PCM is read-only. It is not uploaded, modified or persisted by this module. Candidate generation remains reproducible from the effective parameters and variation index.

## Boundaries and honest maturity

This is an evidence-based expert search, not a trained generative neural network. It does not invent musical meaning, replace listening, certify mastering compliance, or promise that a higher technical score sounds better to every listener. The default profile is a starting point; producers can adjust its score weights and targets to match the task.

The SAM repository currently documents neural orchestration and contracts, but its neural-system contract records runtime, inference and training as not implemented/disabled, and no trained audio-model weights are bundled. The existing C# music engine also explicitly identifies its backend as deterministic procedural synthesis. Accordingly, this release does not claim neural audio inference, voice cloning, model training or an autonomous AI producer. A future model adapter must provide a verified model artifact, digest, licence/provenance, uncertainty and resource limits, and must pass the Reaper/SAM admission contract before execution.

## Cross-repository ownership

| Repository | Capability used or boundary preserved |
|---|---|
| Reaper | Owns cross-domain policy and composition orchestration. The companion Reaper contract admits only bounded, approved local worker searches. |
| DAK | Its audio pipeline and GENREFLOW contracts remain the admission reference for offline audio/MIDI requests; they do not replace Ventu's renderer. |
| Pytyliki | Audio DSP ownership was migrated to VentuSample. Only generic native mechanisms may be reconsidered through an independent, versioned ABI and parity tests. |
| SAM | Supplies neural-governance principles and future provider admission. No non-existent model runtime is treated as executable. |
| Kaskad | Mathematical/cognitive research is not silently promoted to a production audio kernel; any future adoption requires numerical fixtures and listening/quality parity evidence. |
| OPlague | Device and package trust evidence can inform a future plugin-admission boundary; it is not an audio processor or VST host. |
| Potreby | The audio-source manifest can be treated as an optional local reference/asset catalogue. Its records are marked user-supplied and do not infer placement or rights; every source still needs local inspection and rights approval before production use. |
| Kungen | Its non-audio domain capabilities are not forced into the music DSP path. |

## Existing workstation and plug-in maturity

VentuSample already contains a native track/mixer/render engine, recording interfaces, offline export/mastering, native effect processors and an optional Steinberg VST3 effect-host target. The VST3 target is disabled by default and requires an externally installed Steinberg SDK. Its documented v1 scope is mono/stereo 32-bit-float audio effects; instruments, MIDI event routing, multi-bus/sidechain support, plug-in editor hosting, persistent plug-in state and full automatic delay compensation remain outside that v1 surface. This work does not silently claim those gaps are closed, nor does it add legacy VST2 binary loading.

The DAW engine's current project validator still documents MIDI event playback as not implemented. Offline MIDI generation/export and a standalone DAW's MIDI-instrument playback are different capabilities; one must not be inferred from the other.

## Verification

The focused C++ test exercises option bounds, deterministic selection, re-render parity, read-only reference conditioning and cancellation. The Reaper policy fixture covers malformed requests, candidate limits, remote execution, real-time callback execution, external transfer and missing approval.

Build with the repository's normal CMake test configuration and run:

```sh
cmake -S . -B build -DVENTU_BUILD_TESTS=ON
cmake --build build --target ventusample_generation_intelligence_tests
ctest --test-dir build -R 'generation-intelligence|sample-quality' --output-on-failure
```

The optional Steinberg VST3 host has a separate SDK prerequisite and is not needed for this test.
