# VentuSample Sovereign Beat 77 — implementation contract

## Generation path

The existing offline renderer remains the single audio executor. The new
`ventusample_creative_pack` CMake target composes the existing generator,
CineForge sound design and the Sovereign 77 manifest writer. It is no longer
an orphan source file: CMake builds and tests the same Creative Pack entry
point used for exports.

Every music-bearing pack writes `creative_pack.json.sovereign_beat` with all
77 ordered IDs, canonical key/group/realization/evidence fields, a per-item
status, human-readable value/disposition and a non-empty Reaper-ready receipt. The writer validates that the
compiled catalogue has exactly IDs 1–77 in order and fails closed if it drifts.
Each receipt binds the stable item ID and key to the resolved value, so the
manifest can be projected into Reaper's seven-field policy plan without
inventing evidence.
The schema is `schemas/ventusample.sovereign-beat-77.v1.schema.json`.

## Sample-pack adaptation

The pack preserves four asset roles:

- `Music/`: generated loops and full mixes.
- `Stems/`: drum, bass and melody exports when requested.
- `OneShots/`: the existing eight core sounds plus dedicated open hat, ride,
  crash, tom, shaker, cowbell, woodblock and flam exports.
- `SoundFX/`: optional CineForge procedural sound-design assets.

The one-shot cap is 16 roles per variation, keeping the worst-case
16-variation export within 256 WAV assets for the one-shot lane.

## Native generator coverage

The lower-level `generatePack()` API uses the same compiled catalogue and
fails closed if it is not canonical. Every native loop, melody, drum, bass and
one-shot export writes the same `sovereign_beat` block into
`ventusample_manifest.json`; no separate desktop-only path can skip it.
The native `OneShotKit` now exports the same 16 dedicated hit roles and reports
the matching file count in progress/cancellation receipts. Its test verifies
the complete 77-entry manifest and every added one-shot output.

## Coverage semantics

“Resolved” means the feature has an explicit renderer, asset, parameter,
processing, source or arrangement disposition in the request manifest; it does
not falsely assert that all 77 concepts are 77 independent WAV files. For
example, BPM is a render parameter, headroom is an export/mastering constraint,
and intro/outro are arrangement roles. Source-dependent field recordings,
Foley and real vocals must be supplied by the user or explicitly labeled as a
procedural substitute. The generator must not claim a synthesized substitute
is an authentic field recording or vocal take.

For a non-musical OS/application/game soundbank, the same 77 identifiers are
preserved with `status=not_in_scope` and `complete=false`; it is not
misrepresented as a beat. Music-bearing sample packs must carry all 77 with
`status=resolved`.

## Reaper authority and conformance

Reaper owns the canonical admission policy in
`ecosystem/ventusample/sovereign_beat_77_v1.rpr`. It accepts only exactly
77 ordered entries with canonical evidence and a non-empty receipt, and
rejects duplicates, reordering, missing IDs, unresolved entries and unknown
versions. VentuSample calls the policy through
`integrations/reaper/sovereign_beat_77_v1.rpr`; Reaper remains the policy
plane while VentuSample remains the DSP/render plane.

The C++ Creative Pack and native generator tests verify the emitted manifest,
77 records and receipts, the final catalogue key, eight new percussion
one-shots and the non-musical soundbank scope. Reaper CI checks the policy on both the reference interpreter and
bytecode VM.
