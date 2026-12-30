# VentuSample Industry Delivery Assurance 2026

**System name:** Industry Delivery Assurance (IDA-26)  
**Contract:** `ventusample.industry-delivery-standard.v1`  
**Profile source:** `distribution/industry-delivery-standard-2026.v1.json`  
**Schema:** `schemas/industry-delivery-standard-2026.v1.schema.json`  
**Status:** policy and contract introduced; native meter qualification, evidence receipt production, desktop export wiring, and CI execution remain to be verified.

## Purpose

IDA-26 turns "industry quality" into a versioned delivery decision. It does not invent a single global loudness target or pretend that a numeric score can judge musical quality. It combines the existing native Sample Quality Gate, the pack manifest and SHA-256 layer, export metadata, a destination-specific policy, and a required human audition.

The system has three release outcomes:

- **PASS** — every mandatory requirement for the selected destination profile has evidence.
- **HOLD** — a required measurement is not sufficiently trustworthy, or an explicit human review is still pending.
- **FAIL** — a mandatory technical, format, metadata, rights, alignment or destination rule is violated.

The existing 0–100 technical score remains useful for diagnostics and trend analysis. It is not a compliance certificate and must never override a failed mandatory requirement.

## Why profiles, not one loudness preset

Sample assets are not finished broadcast programmes. One-shots, loops, stems and full-programme masters have different purposes:

- One-shots need their attack, body and natural decay preserved. Short sounds may not produce a meaningful integrated LUFS value.
- Loops need accurate tempo, meter and bar-grid metadata, plus a listening check for musical continuity.
- Stems need common start origin, sample rate, frame count and relative balance. Normalizing each stem independently can destroy the intended summed mix.
- Broadcast programmes have a distinct loudness delivery target. EBU R 128 specifies programme loudness at -23 LUFS and a maximum true peak of -1 dBTP. That target belongs to the separate broadcast profile, not to every sample in a pack.

The 48 kHz / 24-bit WAV default is VentuSample's conservative project delivery policy, not a claim that every distributor mandates that exact combination. 44.1 kHz, 88.2 kHz and 96 kHz are accepted for compatibility or higher-rate source workflows when they are genuinely supported by the source and export path. Float32 remains the internal/intermediate format by default; PCM24 is the default sample-pack delivery format.

## Delivery profiles

| Profile | Mandatory checks | What must not be forced |
|---|---|---|
| One-shot | WAV PCM24, supported sample rate, non-silent finite PCM, no clipping, qualified true peak, DC check, manifest/hash, cleared rights, audition | No universal LUFS target; no forced tail trimming or transient flattening |
| Loop | One-shot core + tempo, time signature, bar count and grid-length calculation within ±1 frame; loop audition | No auto-fix that changes groove or chops the tail without approval |
| Stem bundle | One-shot core + common start origin, sample rate, bit depth, channel policy, frame count, render ID and seed | No per-stem loudness normalization |
| Broadcast programme | Separate EBU R 128 profile: -23 LUFS and max -1 dBTP | Do not apply this profile to individual samples or stems |
| Splice Sounds 2026 | Selected sample-pack profile + rights and human review; no generative-AI-created audio under the currently published Splice policy | Do not generalize Splice's destination policy to every other marketplace |

## Mandatory signal rules

1. Decode the exact exported file again. Do not inspect only an in-memory buffer and assume the serialized file is identical.
2. Confirm container, encoding, bit depth, sample rate, channel count, frame count, duration and all declared manifest values against the decoded file.
3. Require zero clipped samples, no digital silence, bounded DC offset, and a measured true peak not above the selected profile ceiling.
4. Distinguish a **measured ITU-R BS.1770-compatible true peak** from VentuSample's current inter-sample estimate. An estimate is useful for diagnostics but cannot earn PASS until its implementation has been independently qualified against reference vectors.
5. Run stereo correlation and mono fold-down diagnostics. A phase-risk finding normally produces HOLD for explicit listening/compatibility review, not an automatic failure of intentionally wide sound design.
6. Calculate loop-grid length from sample rate, tempo, time signature and bar count. Verify stem bundle alignment at frame precision.
7. Do not force LUFS normalization on sample assets. Record loudness measurements when meaningful; unavailable LUFS on a short one-shot is informational.
8. Preserve render identity: seed, render ID, toolchain version, resampler ID and relevant processing profile.

The DC threshold and duration bounds in IDA-26 are explicit VentuSample house limits. They are not presented as universal published industry tolerances.

## Manifest, rights and provenance

The existing `ventusample.pack-manifest.v1` is the foundation. IDA-26 requires that pack and asset metadata be complete, file paths remain inside the pack root, duplicate IDs/paths are rejected, and SHA-256 values match the actual exported file bytes.

Commercial release requires an explicit rights status of `original`, `licensed` or `public_domain`, with redistribution and derivative permissions enabled. `unknown`, `restricted` or a bare user-confirmation is not enough for an automated commercial-release PASS. The system validates declarations; it cannot independently prove that a declaration is truthful or provide legal advice.

Source provenance is recorded separately from rights: human-recorded, procedural, licensed source, AI-generated, or unknown. Destination policies are applied at release time. In particular, Splice's published 2026 content policy says it does not accept generative-AI-created audio for its Sounds catalog. IDA-26 therefore rejects that provenance for the Splice profile, without imposing the same restriction on every other destination.

## Reaper and VentuSample responsibility boundary

- **VentuSample native audio domain:** generates and renders audio; decodes the final WAV; measures PCM/signal properties; writes pack manifests and SHA-256; produces the evidence receipt.
- **Reaper:** owns the versioned delivery decision policy, validates profile/evidence shape, checks destination admission and fails closed when evidence is missing or unqualified.
- **Human reviewer:** auditions one-shots, loop seams, stems and pack coherence; approves or rejects creative readiness.
- **CI:** runs native signal-gate tests and Reaper contract tests in both the reference runtime and bytecode VM. A green contract test does not prove an audio file passed; it proves the gate logic is deterministic.

This preserves Reaper's policy/orchestration role and avoids a second copy of Ventu's DSP implementation.

## Evidence receipt

Every export candidate should produce `ventusample_quality_receipt.json` containing:

- standard schema and version, selected profile, destination and profile revision;
- application, renderer, resampler and meter versions;
- asset paths, identities, file hashes and decoded format properties;
- measurement values with method labels, including whether true peak was measured or estimated;
- stable issue codes, severity, explanation and remediation;
- loop-grid and stem-alignment evidence where applicable;
- rights/provenance declarations;
- human reviewer decision and timestamp;
- final PASS/HOLD/FAIL result.

The receipt is not cryptographically signed in this increment. Do not describe it as a signed certificate until signing, key custody and independent verification exist.

## Acceptance criteria

- Given a clean PCM24 WAV and a valid one-shot profile, when the exported file is re-decoded and all required measurements, manifest, hashes and rights evidence pass, then the result is PASS only after human audition approval.
- Given a true-peak estimate but no qualified ITU-R BS.1770-compatible measurement, when the asset is evaluated, then the result is HOLD rather than PASS.
- Given an asset with clipping, unsupported encoding, invalid metadata, hash mismatch or unknown rights, when it is evaluated for commercial release, then the result is FAIL.
- Given a loop whose frame count does not match its declared musical grid within one frame, when it is evaluated, then the result is FAIL.
- Given a stem bundle with a different start origin or frame count, when it is evaluated, then the result is FAIL.
- Given a short one-shot for which integrated LUFS is unavailable, when all applicable signal checks pass, then missing LUFS alone does not fail the asset.
- Given a Splice Sounds destination and generative-AI-created audio provenance, when the profile is evaluated, then the result is FAIL.

## Current implementation gaps

The native Sample Quality Gate already measures peak/RMS, an inter-sample peak estimate, DC offset, clipping, stereo correlation, mono fold-down, crest factor and a bounded spectral profile. The existing pack manifest already records asset descriptors and SHA-256. IDA-26 intentionally reuses both.

Before any release may be labelled IDA-26 PASS, the remaining implementation work is:

1. qualify or replace the current inter-sample estimate with a tested 4x-or-better ITU-R BS.1770-compatible true-peak meter;
2. add profile-aware export checks for format, sample rate, bit depth, channel layout and loudness policy;
3. decode the serialized WAV and compare its properties with the manifest;
4. enforce commercial rights/provenance policy and validate all paths and hashes;
5. calculate loop-grid and stem-bundle invariants;
6. generate the machine-readable evidence receipt;
7. wire the native gate into the desktop final-export path so non-PASS results cannot enter the release bundle;
8. add a listening-review state and capture reviewer/time/evidence;
9. execute the native suite and Reaper policy suite on the exact commit and platforms claimed.

Until these items are completed and evidenced, the feature is **policy designed / partial implementation**, not certified or fully production-enforced.
