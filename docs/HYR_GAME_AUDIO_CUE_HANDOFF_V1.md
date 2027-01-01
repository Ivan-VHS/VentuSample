# HYR game-audio cue handoff v1

**Contract:** hope-you-rise.audio-cue-handoff/v1  
**Audio owner:** VentuSample  
**Engine owner:** HopeYouRise / HYR  
**Policy owner:** Reaper

## Purpose

HYR and consuming games may emit stable semantic cue identifiers when a game event has already been committed. VentuSample owns the mapping from those identifiers to sample assets, synthesis/DSP graphs, rendering and audio-device output.

The cue handoff is event metadata, not an audio subsystem inside HYR.

## Minimal event envelope

A producer-facing event should identify:
- schema and schema version;
- stable cue ID (for example, combat.hit.confirmed or round.result);
- authoritative simulation tick;
- source entity slot and generation, if applicable;
- monotonic sequence within the source session;
- optional bounded scalar parameters whose units and ranges are declared by the cue registry.

The event carries no raw sample pointer, file path, device handle, plugin pointer or executable DSP payload.

## Thread and lifetime boundary

- Gameplay emits or queues immutable cue events after the authoritative state transition.
- Parsing, asset lookup, sample loading, graph construction, allocation, logging and rendering stay on VentuSample control/worker threads.
- Any real-time callback consumes only prepared immutable render state and preallocated buffers using target-qualified bounded synchronization.
- Missing cues, stale entity generations, duplicate sequence numbers and full queues produce an explicit drop/diagnostic outcome; they never block the simulation.
- Offline rendering is the preferred deterministic acceptance path.

## Replay behavior

Replay records semantic cue IDs and tick identity, not machine-specific audio-device timing. The audio product may render the same cue timeline with different approved assets or output devices; it must not feed device timing back into the game simulation.

## Acceptance

- Version and validate every cue ID against a registry.
- Keep cue payload sizes bounded and reject unknown fields in strict mode.
- Verify that queue overflow and missing assets cannot stall or mutate gameplay.
- Add a deterministic offline-render fixture in VentuSample before calling a cue profile implemented.
- Record sample-bank, DSP graph and renderer revisions in the audio render receipt.

## Exclusion

No HYR mixer, DSP engine, audio codec, sample bank, device callback or creative asset pipeline is added by this contract. Those capabilities remain in VentuSample.
