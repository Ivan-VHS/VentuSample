# VentuSample Full Beat Composition Contract v1

## Product boundary

VentuSample owns offline DSP, sample synthesis, composition rendering and audio export.
Reaper owns the cross-project musical/session contracts, orchestration and evidence policy;
it does not synthesize audio or run interpreter work in an audio callback. This follows
Reaper's delegated audio capability boundary: a Reaper adapter or catalogue entry is not
evidence of a live editing bridge. The two products share versioned composition metadata
and acceptance evidence without duplicating the DSP engine.


A full beat is a complete instrumental arrangement, not a one-shot, transition effect,
short loop, or loose collection of sound events. The Full Beat Composer uses the native
offline C++20 composition engine. It does not substitute an external procedural script,
and it does not claim that a short loop is a finished song.

## Canonical arrangement

The production preset renders 48 bars in 4/4. At 93 BPM this is approximately 2:04.

| Section | Bars | Purpose |
|---|---:|---|
| Intro | 4 | Establish the tonal and rhythmic identity |
| Verse A | 8 | Main groove and first melodic statement |
| Pre-hook build | 4 | Increase energy and lead into the hook |
| Main hook | 8 | Strongest and most recognisable motif |
| Verse B | 8 | Return with controlled variation |
| Final hook | 8 | Restore the central motif at full energy |
| Bridge break | 4 | Remove density and create contrast |
| Outro | 4 | Resolve and exit the arrangement |

Short 4-, 8-, 16- and 32-bar renders remain available to the core API for phrase work.
The desktop Full Beat Composer explicitly requests the 48-bar form.

## Export contract

The master is exported as `full_beat_master.wav`. Each section/lane phrase is rendered
by the existing VentuSample production engine through dedicated internal targets
(`Harmony`, `Lead`, `Bass`, `Kick`, `Snare`, `HiHat`). This reuses the production
sampler coloration, instrument patches, drum transients, bass synthesis, swing, humanisation,
and deterministic seed domains. The former oscillator-only Composition Rework renderer
has been removed.

A 48-bar request is rejected unless the arrangement contains drums, an independent
bassline and at least one harmonic/melodic lane (or a supplied musical source). A texture
or FX layer alone can never satisfy the full-beat contract.

The standard render exposes seven independently editable stereo stems:

- Harmony
- Main Motif
- Bassline
- Kick
- Snare
- Hi_Hat_Percussion
- Vinyl Texture

When a source recording is supplied, `Source Rework` is exported as an eighth stem.
All stems share the master timeline and retain their own MIDI events. Individual stems
bypass the master bus; sampler coloration remains part of each instrument lane. Their
pre-master mix gains are baked into the exported WAV files and recorded in the manifest,
so the stems can reconstruct the pre-master sum. The summed mix passes through the shared
master bus once, so bus compression, filtering and saturation are linked across the full
arrangement. Per-stem loudness or peak normalisation is disabled because it would destroy
the relative mix balance. The master follows the user's chosen WAV
format, peak/loudness settings, true-peak ceiling and dither settings.

Optional MIDI is written to `full_beat.mid`. The arrangement map is written to
`full_beat_manifest.json`, which records the engine version, tempo, bar count, key,
scale, stem names and named song sections.

## Acceptance gates

The full-beat suite must prove:

1. A default composer request is 48 bars.
2. A 48-bar render at 93 BPM exceeds two minutes.
3. The arrangement contains all eight named sections in order.
4. The seven core stems are independent, non-empty, and exactly timeline-aligned.
5. Kick, snare and hi-hat remain separately editable and their MIDI events survive
   into the combined master event stream.
6. The same seed and request produce byte-stable sample output.
7. The main hook and final hook reuse the same recognisable motif, while Verse B
   differs from Verse A.
8. The hook is materially stronger than the intro and the bridge has a measurable
   dynamic drop relative to the hook.
8. Empty layer selection, unsafe tempo and unsupported bar counts fail closed.
9. The WAV export preserves stem balance; only the master receives the selected
   loudness/peak treatment.

The contract is executable in `tests/test_composition_rework.cpp` and registered as
`ventusample-full-beat-composition-v1` in CTest. The dedicated GitHub Actions workflow
builds and runs that gate on relevant changes.

## Release rule

Passing engineering checks is necessary but not sufficient for a production music release.
A human listening review must still confirm groove, musicality, sound selection, transitions,
mix translation and genre identity on headphones, monitors and mono playback. Do not label
a render as release-ready solely because its WAV file was written successfully.
