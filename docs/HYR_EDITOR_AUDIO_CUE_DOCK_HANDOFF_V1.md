# HopeYouRise editor audio-cue dock handoff v1

**Task:** 2027-01-01-hyr-zig-native-profile  
**Audio authority:** VentuSample  
**Game-policy authority:** Reaper  
**Scene/runtime authority:** HopeYouRise C17 HYR  
**Device/output authority:** Duck (DAK)

## Current editor behavior

The HopeYouRise Studio Audio tab is an integration/status surface only. The C17 editor bridge contains no mixer, DSP graph, codec, sample bank, stream callback or device enumeration. The UI must not imply that audio playback is already implemented inside HYR.

## Cue event contract

The authoritative game transition emits a semantic cue event with:

- schema identifier: hyr.audio-cue.v1;
- stable cue_id, not a file path;
- world_id, entity index and generation when an entity is the source;
- simulation tick and deterministic sequence number;
- optional scalar parameters and a versioned game-context identifier.

The event is emitted after the state transition is committed. It is not emitted from the render loop and it does not carry wall-clock timestamps as simulation authority.

## VentuSample ownership

VentuSample owns:

- cue_id to sample/asset mapping and project metadata;
- sample import, editing, instruments and creative authoring;
- DSP, mixing, effects, stems and offline rendering;
- sample licensing/provenance and export validation;
- audio buffering and render scheduling on its owned workstation paths.

Duck owns the selected output device and user-session stream lifecycle. VentuSample may submit a render request to an authorized Duck output provider; device timing never advances the HYR world.

## Reaper/editor boundary

Reaper validates the semantic cue ID and the point in the gameplay transition at which it may fire. The HopeYouRise editor may preview a cue mapping through an explicit VentuSample adapter in a later stage. It must not open sample files or call DSP directly from the native C17 runtime.

## Acceptance

A future connected preview must prove:
1. identical committed gameplay state produces the same ordered cue IDs and sequence numbers;
2. unknown cue IDs produce a bounded missing-mapping result;
3. audio render failure cannot roll back or advance the simulation;
4. mute/solo/preview actions are editor/session state, not gameplay state;
5. all sample bytes and DSP buffers remain owned by VentuSample.
