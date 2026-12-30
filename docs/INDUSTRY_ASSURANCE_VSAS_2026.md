# VSAS 2026 — VentuSample Standard Assurance System

**Contract:** `ventusample.industry-assurance.v1`  
**Policy version:** 1  
**Automatically enabled profile:** `sample_pack_production_2026`

## Operating rule

VentuSample runs in automatic best mode. The generator, repair stage, read-back audit, integrity checks, source policy and final disposition execute without a human approval queue or a manual review state.

The release rule is deliberately fail-closed:

- Built-in procedural generation with no external audio or custom instrument inputs can become eligible for automatic local distribution after every technical gate passes.
- Imported WAV samples, reference audio and external VTI recipes are blocked from automatic distribution. The current contract does not collect cryptographically verifiable licenses or source-chain permissions, so it does not pretend to infer them.
- A failed or incomplete asset, failed digest, unsupported format, unrepairable signal error, or unavailable check blocks the whole pack.
- No external marketplace, streaming service or cloud publishing account is silently accessed. This status means the local pack is ready under the declared VentuSample profile, not that a store listing has been uploaded.

There is no `review_required` or human-approval outcome. External sources are either supported by a future machine-verifiable rights contract or blocked automatically.

This is internal profile conformance, not a third-party certification, a legal opinion or a guarantee of artistic quality.

## Implemented profile: Sample Pack Production 2026

The current automatic content-factory profile requires:

- RIFF/WAVE with uncompressed linear PCM, 24-bit.
- 44.1 kHz, 48 kHz or 96 kHz; mono or stereo.
- Valid container metadata, complete frames and a successful full decode.
- A minimum technical score of 75/100, no Error-level quality issue, converged analysis, DC offset within 0.005 and VentuSample's internal inter-sample peak estimate below the conservative delivery ceiling.
- SHA-256 and byte size for every final WAV after all corrections and re-encoding.

The working limiter target is more conservative than the declared `-1 dBTP` ceiling to leave margin for integer PCM24 quantization. The actual measured value remains in every per-asset evidence record.

48 kHz / PCM24 is the default production setting; 44.1 kHz and 96 kHz remain supported. Higher sample rate or bit depth cannot restore information absent from the source.

## Automatic best-mode pipeline

1. Freeze the generator inputs, seed, profile and export parameters.
2. Render through VentuSample's existing offline DSP, rack, Living Enhancer, mastering, stem, MIDI and CineForge paths.
3. Run the in-memory Sample Quality Gate.
4. Apply only conservative, deterministic corrections to a working copy:
   - remove measured DC offset;
   - apply an 8x oversampled linked-channel true-peak limiter.
5. Re-run the quality analysis. If the signal still fails, is clipped, silent, phase-unsafe, non-finite or outside the supported profile, stop. Never disguise unrecoverable clipping by lowering gain after the fact.
6. Enumerate every generated WAV, including CineForge assets. Probe the WAVE structure, decode it from disk and check channels, rate and frame counts.
7. If a safe correction is needed after export, write a new PCM24 working file, probe and decode the final bytes again, and re-run the full quality gate.
8. Calculate SHA-256 only from the final on-disk bytes; record the digest, byte size, measurements and all automatic repair actions per asset.
9. Write `creative_pack.json` with `ventusample.industry-assurance.v1` evidence.
10. Publish the directory with a same-filesystem staging-to-final rename only after the complete pack passes. On failure, the staging directory is removed and no partial final package is exposed.

The repair stage does not attempt to reconstruct clipped transients, repair severe phase cancellation, infer artistic quality, or denoise/de-reverb source material. Such cases fail closed.

## Reaper policy execution boundary

`integrations/reaper/industry_assurance_v1.rpr` is an executable policy contract. CI runs its positive and negative fixtures through both the Reaper reference interpreter and bytecode VM. The native Content Factory enforces the same versioned source and release predicates directly in the production render/export path.

The current desktop binary does not invoke the Reaper runtime as a per-pack subprocess or embedded evaluator. Reaper participation is therefore an executable policy/conformance gate in CI, while native VentuSample performs the actual local release admission. No runtime invocation is claimed until a dedicated native bridge for loading and executing this policy is implemented.

## Automatic source policy

The automatic distribution profile accepts only the built-in deterministic generator and CineForge synthesis with no external media or custom recipes. The following inputs set the release disposition to `blocked_unverified_external_source`:

- `Parameters::sourceSamplePath`
- `Parameters::proceduralInstrumentPath`
- `CreativePackSettings::referencePath`

This policy is intentionally conservative. A filename, user assertion or an unverified text license is not machine-verifiable rights evidence. The generated-only state records input provenance; it is not a third-party legal certification or a warranty of non-infringement.

## Reaper policy contract

`integrations/reaper/industry_assurance_v1.rpr` defines the same automatic disposition rules. CI executes the Reaper conformance fixtures through both the reference interpreter and bytecode VM. The native VentuSample content factory applies the corresponding source and release policy in the desktop/API generation path.

The normalized 16-field Reaper report is:

| Index | Meaning |
|---:|---|
| 0 | Contract identifier |
| 1 | Profile identifier |
| 2–3 | Discovered / post-export verified WAV assets |
| 4–5 | Failed assets / SHA-256 failures |
| 6–7 | External source inputs / unverified source-rights inputs |
| 8 | Minimum technical score |
| 9–10 | Maximum internal true-peak estimate / declared ceiling, milli-dBTP |
| 11–12 | Format profile / native quality checks passed |
| 13 | Automatic policy violations |
| 14–15 | Generated-only provenance complete / automatic distribution eligible |

Outcomes:

- `REJECT_TECHNICAL_NONCONFORMITY`: missing or malformed evidence, failed quality, digest or format check.
- `BLOCKED_AUTOMATIC_POLICY`: external source, unverified provenance or another automatic policy violation.
- `READY_FOR_AUTOMATIC_DISTRIBUTION`: every technical and generated-only source-policy requirement is evidenced.

Other profile identifiers are recognized by the schema but cannot pass until their own measurement and delivery gates are implemented.

## Measurement and standards scope

ITU-R published **BS.1770-6 in December 2026**, superseding BS.1770-5. VentuSample's current integrated-loudness meter implements the Annex 1 K-weighting and gating workflow for mono/stereo programme measurement. The mastering path has an 8x windowed-sinc true-peak limiter/estimator, but this internal implementation has not yet been validated as a standards-grade broadcast meter against the complete ITU true-peak conformance corpus. The manifest labels it as an internal VentuSample estimate.

EBU R 128 v5.0 uses `-23 LUFS` for average programme loudness. This is a broadcast programme target, not a target for each kick, snare, one-shot, or sample pack. VSAS does not normalize individual one-shots to a full-programme LUFS target.

Broadcast Wave Format v2 adds broadcast metadata to the WAV container. Plain PCM24 WAV is not automatically BWF. Broadcast and archive profiles remain blocked until BWF metadata writing/validation and the specific delivery gates are implemented.

Platform masters, studio float intermediates and archive masters are separate profiles. A profile listed in the schema is not considered implemented merely because its identifier is recognized.

## Official standards references

- [ITU-R Recommendation BS.1770-6 (12/2026)](https://www.itu.int/rec/R-REC-BS.1770-6-202612-I/en) was approved on 15 December 2026 and is in force. It supersedes BS.1770-5. The current code identifies its Annex 1 mono/stereo K-weighted loudness path accordingly.
- [EBU R 128 v5.0 (November 2023)](https://tech.ebu.ch/publications/r128/) recommends a -23 LUFS target for average programme loudness. That programme-level recommendation is deliberately not applied to individual one-shots or every sample asset.
- [EBU Tech 3285 v2 — Broadcast Wave Format](https://tech.ebu.ch/publications/tech3285/) defines BWF with broadcast metadata. VentuSample's present PCM24 export is not labelled BWF.

These are profile references, not a claim that VentuSample holds EBU/ITU conformance certification. The internal 8x true-peak estimator remains explicitly labelled as an estimate until it has passed the applicable published conformance test set.
## Verification and CI

CI is configured to run:

- Native automatic quality repair tests, including repair/re-check and unrepairable-input fixtures.
- Creative Pack generation, external-source blocking and failed-stage cleanup tests.
- Full post-export decode/read-back, hashing and manifest checks through the content-factory test target.
- Reaper policy conformance in the reference interpreter and VM.
- JSON Schema syntax validation and existing pack-manifest checks.

A queued, skipped or unexecuted check is unverified, never a pass.
