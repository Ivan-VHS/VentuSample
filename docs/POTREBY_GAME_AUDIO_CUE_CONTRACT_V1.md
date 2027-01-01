# Potreby game-audio cue handoff v1

**Audio owner:** VentuSample.  
**Simulation owner:** Potreby / DAK game runtime.  
**Transport owner:** trusted DAK host audio service.

Potreby emits semantic cue intent, not audio buffers or device commands. The DAK host may forward an accepted cue event to VentuSample, which owns sound selection, DSP, mixing, playback and audio assets. The game-session lease deliberately contains no audio-device capability.

## Event identity

Each cue carries a match-scoped identifier, simulation tick, monotonic cue sequence, cue key and bounded intensity/duration metadata. Duplicate or stale sequence values are rejected by the host adapter. Tick order is authoritative; wall-clock arrival order must not rewrite simulation history.

## Allowed v1 cue keys

The initial vocabulary is limited to generic game events: `hit.light`, `hit.heavy`, `hit.special`, `guard.contact`, `round.start`, `round.end`, `match.won`, `match.lost`, and `ui.confirm`. The cue key selects a VentuSample-owned profile; it does not select an arbitrary file path or plugin.

## Safety and reproducibility

The schema denies unknown fields, raw paths, arbitrary plugin identifiers and unbounded payloads. VentuSample may choose a local default cue or report an unavailable mapping. It must not mutate Potreby's deterministic combat state, and the audio render must not become an input to authoritative simulation. The audio adapter is optional and can be absent without preventing headless combat tests.
