# HYR → VentuSample audio task handoff v2

**Owner:** VentuSample creative audio, sample generation and DSP  
**Consumer:** HYR and consuming games  
**Status:** offline authoring/integration boundary; HYR does not contain an audio runtime.

## Responsibilities

HYR may emit typed, timestamped cue intent (event ID, simulation tick, source generation, cue ID and bounded parameters). VentuSample owns sample authoring, stem generation, DSP graphs, audio asset metadata and offline render/export. The consuming game or DAK host owns playback scheduling and the audio device.

## Task execution

Long-running sample analysis, stem rendering and pack preparation are offline jobs. They can be represented as bounded job manifests and dispatched by the host worker provider. They must not block HYR's deterministic fixed-step loop, mutate authoritative game state or load arbitrary native plugins.

## Handoff contract

- stable cue/asset IDs; no file path or pointer as identity;
- explicit sample rate, channel layout, frame count and peak/RMS metadata;
- versioned output format and provenance;
- deterministic input manifest and tool version;
- cancellation, timeout and partial-output cleanup policy;
- audio content stays in HYRPAK or the consuming game's approved asset package.

## Acceptance tests

Validate cue schema/version, missing asset IDs, invalid channel/rate combinations, duration overflow, deterministic manifest ordering, interrupted export cleanup and stale source-generation rejection. No editor/IDE or audio-device stack is added to HYR by this handoff.
