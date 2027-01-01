# Audio-domain ownership

**Canonical owner:** VentuSample

VentuSample is the sole application-level owner of audio production, audio runtime, DSP and playback capabilities across this project portfolio.

## Owned by VentuSample

- Sample generation, import, editing, trimming, slicing, resampling and audition.
- Audio DSP, filters, dynamics, mastering, loudness analysis and quality validation.
- Instruments, sample playback, mixing, buses, routing, plug-in hosting and offline rendering.
- Project/session state for audio production, recording and rendered stems.
- Audio asset provenance, licensing metadata, pack manifests and export receipts.
- Optional native extensions (including C11/C++20 and Zig kernels) that remain behind VentuSample-owned, versioned interfaces.

## Integration boundary

HopeYouRise/HYR produces deterministic semantic cue identifiers and simulation metadata only. It does not embed a mixer, DSP graph, codec, sample bank, file loader, audio callback or device lifecycle.

Reaper owns language and game-policy contracts; it does not become an audio workstation or audio runtime.

Duck or another trusted platform host owns physical device/session services. Platform output must not cause simulation ticks to advance and must not introduce a second product-owned DSP engine.

## Cue interchange

Cross-project events use a versioned semantic envelope with bounded scalar parameters, stable cue IDs, simulation tick identity, entity generation and a monotonic sequence. They never carry raw sample pointers, file paths, device handles, plug-in pointers or executable DSP payloads.

Asset resolution, sample loading, graph construction, allocation and rendering remain within VentuSample. Missing cues or full queues must yield bounded diagnostic/drop results and must never block or mutate gameplay.

## Verification requirements

- Validate cue IDs and schema versions against an explicit registry.
- Verify that queue overflow, stale entity handles, duplicate sequence numbers and missing assets cannot stall simulation.
- Add deterministic offline-render fixtures before claiming a cue profile implemented.
- Record sample-bank, DSP-graph and renderer revisions in each render receipt.
- Keep all audio targets and native audio extensions inside this repository.

