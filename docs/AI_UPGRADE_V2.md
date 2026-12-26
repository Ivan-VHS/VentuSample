# VentuSample Music Intelligence Upgrade v2

**Role:** specialized music/audio AI. This repository is the only owner of neural audio/DSP modules across the ecosystem.

## Current baseline

The code has a versioned ONNX-oriented model manifest, weights SHA-256 validation and an `INeuralMusicBackend` interface. The Reaper audio contract permits only deterministic offline-worker execution and explicitly rejects audio-callback inference and external upload. These interfaces do not by themselves provide an inference engine or shipped model weights.

## Product architecture

Build a modular offline music pipeline:

1. **Audio intake:** decode/probe, sample-rate and channel normalization, loudness and clipping inspection, file provenance.
2. **Analysis:** tempo and beat tracking, key/chord estimation, bar/section segmentation, transient and timbre features, genre/style fingerprinting, harmonic/rhythmic similarity and stem metadata.
3. **Arrangement intelligence:** bar-aware structure proposals, transitions, drum/bass/harmony role separation, motif recurrence and energy curves.
4. **Generation:** text-to-music, symbolic MIDI/pattern generation, continuation, variation, stem-aware re-arrangement and controlled style conditioning.
5. **Enhancement:** denoise, source separation, transient repair, tonal balance and spatial processing with transparent before/after comparison.
6. **Delivery:** deterministic render settings, loudness targets, clipping/true-peak checks, stem alignment, metadata and provenance manifest.

## Model registry and validation

Extend the current manifest with task schema, immutable version, artifact digest, opset/runtime compatibility, input/output tensor schemas, sample-rate/channel constraints, maximum duration, maximum memory, license, dataset provenance, safety restrictions and benchmark results. Reject path escapes (including symlink escapes), mismatched hashes, unsupported opsets, unapproved downloads and incompatible artifacts.

Keep model weights separate from application binaries. Cache only verified artifacts. Require user approval before downloading large weights or transferring user audio.

## Audio-thread doctrine

Neural inference, model loading, memory allocation and provider requests must never run on the real-time callback. Use bounded worker queues, preallocated buffers, cancellation, explicit deadline and a lock-free or otherwise callback-safe result handoff. A worker miss must degrade gracefully to existing deterministic DSP; it must not block audio playback.

## Quality and evaluation

Use licensed, provenance-tracked reference material. Evaluate onset/beat alignment, timing drift, loudness/true peak, spectral distortion, stem leakage, phase correlation, transient preservation, artifact rate, musical coherence and user-rated usefulness. Maintain genre- and task-specific golden sets. A generated file is not accepted until decode, format, duration, clipping and metadata checks pass.

## Delivery

**V1:** secure model artifact registry and backend conformance tests.

**V2:** deterministic offline feature analysis and bar-aware arrangement proposals.

**V3:** local generation/enhancement adapters with pinned ONNX/runtime versions.

**V4:** stem workflows, pack-level cohesion and model evaluation dashboards.

**V5:** optional remote providers only with explicit transfer consent, redaction and auditable deletion/retention behavior.