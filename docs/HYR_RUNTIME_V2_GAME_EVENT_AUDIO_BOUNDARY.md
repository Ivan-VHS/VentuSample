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
- HopeYouRise owns the bounded simulation/event transport only. Its native event queue carries pointer-free semantic records (32 inline payload bytes per record) and does not own an audio mixer, PCM callback, audio device, voice allocator or mix scheduler.
- VentuSample owns authored samples, PCM assets, offline DSP, cue design and approved audio rendering.
- DAK owns the physical audio endpoint and callback provider.
- Reaper owns the cue mapping and semantic event validation.
- The simulation/replay stream records semantic event IDs and ordering, not audio PCM buffers. The native C17 event queue orders by tick and assigned sequence; priority is a downstream cue-policy field, not part of the native HyrEvent ABI. Only a game-confirmed event may cross into a confirmed-only cue.

## Required cue envelope

`[schema, event_id, tick, cue_id, entity_slot, entity_generation, gain_permille, pan_permille, bus_id, priority, looping]`

Reject stale entity generations, unknown cues/buses, out-of-range gain/pan, regressing event IDs and events from unconfirmed visual-only effects.

## Verification

Use deterministic cue fixtures with exact event order and cue IDs. Offline rendering quality and loudness remain VentuSample-owned. This task does not port DSP kernels or generate audio assets in HYR.
