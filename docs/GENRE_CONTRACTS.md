# VentuSample genre contracts v1

**Status:** Implemented style envelopes, advisory/strict compliance checks and a versioned export sidecar. The existing `ventusample.pack.v2` manifest and WAV format remain unchanged.

## Built-in profiles

Every existing generator style has a stable profile ID and explicit ranges for tempo, swing, density and derived energy, plus reference coordinates for aggression, brightness and sample affinity. These are authoring envelopes, not claims that every track in a genre must use one exact sound.

## Compliance modes

- Advisory (default): the current renderer parameter policy remains unchanged. The profile is measured and exported, but out-of-envelope choices are allowed.
- Strict (`Parameters::strictGenreContract = true`): tempo, swing, density and derived-energy violations reject a render before audio files are written.

The score is a bounded descriptive similarity score over the declared dimensions. It is not a machine-learning classifier or a substitute for listening.

## Export contract

A successful pack now includes `ventusample_genre_report.v1.json` alongside the existing `ventusample_manifest.json`. Its embedded `profile` object uses the shared identifier `reaper.music.genre-profile.v1` and carries tempo, meter, groove, energy, texture, role and seed data. The outer report records the actual render settings and compliance result.

The profile payload is validated with the same versioned definition as Reaper. VentuSample vendors `schemas/music-genre-profile.v1.schema.json` so report validation works offline; Reaper remains the canonical schema owner. The complete report shape is defined in `schemas/ventusample.genre-report.v1.schema.json`.

The report is written through a temporary file and atomically renamed. Existing report files are never overwritten. Pack v2 compatibility is preserved because the sidecar is separate from the existing pack manifest.

## Boundaries

The profile does not claim real-time playback, VST hosting, tempo-preserving stretch, automatic genre recognition or device control. Rendering remains offline and seeded. Profile ranges are versioned product defaults and may be overridden by the composer through advisory mode.
