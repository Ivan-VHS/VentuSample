# HYR runtime v2 semantic event to audio boundary

**Task:** `2027-01-01-hyr-reaper-runtime-expansion-v2`  
**Owner:** VentuSample — exclusive owner of authored audio, offline DSP and mastering.

## Event contract

The Reaper runtime may emit a bounded semantic event only after the owning gameplay/native provider confirms it. Example classes include:

- `combat.attack.started`
- `combat.contact.clean`
- `combat.contact.blocked`
- `combat.contact.parried`
- `fighter.state.changed`
- `round.state.changed`
- `ui.selection.changed`
- `world.ambience.requested`

A visual particle event or AI-selected action is not itself an audio cue. It must pass the game's event policy and receive an explicit cue mapping.

## Boundary

- VentuSample owns source samples, sample packs, mastering, offline DSP and generated music/SFX.
- HYR owns only its selected bounded game-playback path and voice/mix scheduling.
- DAK owns the physical audio endpoint and callback provider.
- Reaper owns the cue mapping and semantic event validation.
- The simulation/replay stream records semantic event IDs and ordering, not audio PCM buffers.

## Required cue envelope

`[schema, event_id, tick, cue_id, entity_slot, entity_generation, gain_permille, pan_permille, bus_id, priority, looping]`

Reject stale entity generations, unknown cues/buses, out-of-range gain/pan, regressing event IDs and events from unconfirmed visual-only effects.

## Verification

Use deterministic cue fixtures with exact event order and cue IDs. Offline rendering quality and loudness remain VentuSample-owned. This task does not port DSP kernels or generate audio assets in HYR.
