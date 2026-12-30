# VSAS 2026 — VentuSample Standard Assurance System

**Contract:** `ventusample.industry-assurance.v1`  
**Policy version:** 1  
**Primary profile implemented by the content factory:** `sample_pack_production_2026`

## Purpose

VSAS is a fail-closed release-admission system. It checks the files that were actually written to disk, not only the floating-point buffers that were sent to the exporter. A pack can be generated for review without being declared ready for commercial redistribution.

It produces two separate outcomes:

- **Technical conformance:** every discovered WAV was structurally probed, fully decoded again, measured by the local sample-quality gate and hashed with SHA-256.
- **Distribution clearance:** source provenance, ownership, license terms, attribution and redistribution/derivative permissions have been resolved. The current Creative Pack flow does not collect all of these declarations, so it deliberately returns `review_required`; it must not imply that a technically clean sound is legally cleared for sale.

This is an internal, evidence-backed conformance decision against a named profile. It is not a third-party certification, an endorsement by a standards body, or a guarantee of artistic quality.

## Supported profile: Sample Pack Production 2026

The current content-factory admission profile requires:

- RIFF/WAVE files containing uncompressed linear PCM, 24-bit.
- 44.1 kHz, 48 kHz or 96 kHz sample rate.
- One or two channels, according to the asset's intended role.
- A valid, decodable file whose WAVE header, frame count and decoded PCM agree.
- No analyzer Error-level issues, technical score of at least 75, stable repeated analysis, DC offset within the configured gate and an internal inter-sample peak estimate no higher than -1 dBTP.
- A SHA-256 digest and byte size for every WAV in the completed pack.

48 kHz / 24-bit PCM is the default production target; 44.1 kHz remains a valid compatibility rate and 96 kHz is available for workflows that benefit from it. Higher sample rate or bit depth cannot restore information missing from the source. A 32-bit float intermediate belongs to the separate studio-intermediate profile; it is not silently accepted as a PCM24 delivery pack.

The -1 dBTP ceiling is a conservative VentuSample sample-pack policy, not a universal law imposed on every one-shot, DAW, store or streaming service. The reported value is explicitly an internal estimate. An independently validated oversampled true-peak implementation is required before VSAS may describe it as standards-grade true-peak measurement.

## Profiles are not interchangeable

| Profile | Intended output | Applicable rule set | VSAS state |
|---|---|---|---|
| Sample pack production | Loops, stems, one-shots, SFX | PCM delivery, compatibility, per-file signal integrity, metadata and rights | Implemented in content-factory audit |
| Studio intermediate | DAW hand-off / further processing | Float32 headroom, no integer dither, project/session metadata | Profile contract; separate admission implementation required |
| Broadcast programme | Finished broadcast programme | Delivery specification plus ITU-R BS.1770 loudness measurement and EBU R 128 | Not certified by the sample-pack gate |
| Platform master | Streaming / distributor master | The named distributor or platform's current delivery specification | Requires a versioned platform profile; no universal LUFS target |
| Archive master | Long-term preservation | BWF metadata, source provenance, checksums and preservation metadata | Not certified until BWF metadata writing and validation are implemented |

EBU R 128 is a programme-loudness recommendation. Its -23 LUFS target is not a normalisation target for every kick, snare, one-shot or sample pack. Short-form, streaming and cinematic contexts have their own supplements and delivery requirements. VSAS therefore never invents a LUFS target when the selected asset/profile does not call for one.

Broadcast Wave Format is a WAV-based exchange/preservation format with broadcast metadata. A plain PCM WAV and a fully populated BWF file are not treated as equivalent by the archive or broadcast profiles.

## End-to-end admission path

1. Freeze the selected profile, generator revision, seed and parameters.
2. Render offline through the existing VentuSample DSP path.
3. Run the existing in-memory `analyzeSampleQuality` gate. This is the early reject stage, not the final certificate.
4. Enumerate every WAV in the completed pack, including CineForge-generated assets.
5. Probe each RIFF/WAVE container and reject unsupported encoding, bit depth, sample rate, channels or malformed chunk/frame boundaries.
6. Decode every exported file from disk again and check that the decoded sample rate, channel count and frame count match the probed header.
7. Re-run the signal-quality gate on the decoded output. Reject failed, unconverged or over-ceiling assets.
8. Compute SHA-256 over the actual exported bytes and bind it to the file's relative path and technical measurements.
9. Write the evidence into `creative_pack.json` under `industry_assurance`, validated by `schemas/ventusample.industry-assurance.v1.schema.json`.
10. Reaper applies the versioned distribution policy. Missing evidence or rights is a review state, not a passing result.

Any post-export WAV that cannot be opened, decoded, measured or hashed blocks technical conformance. The content factory does not repair or overwrite the rejected file automatically.

## Reaper policy contract

`integrations/reaper/industry_assurance_v1.rpr` is the versioned policy contract for final disposition. In this increment, the native Content Factory enforces the technical gate and writes the JSON evidence; the Reaper policy is checked in CI with executable fixtures. A runtime bridge that reads each generated JSON report and invokes Reaper from the desktop release workflow is still required before claiming that the GUI itself performs the final Reaper adjudication. The policy consumes a normalized 16-field report:

| Index | Meaning |
|---:|---|
| 0 | Contract identifier |
| 1 | Declared profile ID |
| 2–3 | Audio assets discovered / verified after export |
| 4–5 | Failed assets / SHA-256 failures |
| 6–7 | Missing provenance / unresolved rights |
| 8 | Minimum technical score |
| 9–10 | Maximum estimated true peak / profile ceiling, in milli-dBTP |
| 11–12 | Format profile / native conformance checks passed |
| 13 | Manual review items remaining |
| 14–15 | Source provenance complete / redistribution rights resolved |

Reaper returns one of three meaningful outcomes:

- `REJECT_TECHNICAL_NONCONFORMITY`: any required file, format, quality, digest or native check fails.
- `TECHNICALLY_CONFORMANT_REVIEW_REQUIRED`: measurable audio checks pass, but rights, provenance or human review remains unresolved.
- `CERTIFIED_FOR_DECLARED_PROFILE`: every declared technical and distribution requirement is evidenced.

Only `sample_pack_production_2026` is currently enabled for technical certification. The schema can represent future profile IDs, but Reaper rejects them with `REJECT_PROFILE_NOT_IMPLEMENTED` until their own measurement and delivery gates are implemented.

The final label means conformance to the selected VentuSample profile only. It must never be presented as an EBU, AES, SMPTE, distributor or third-party certificate.

## What automation cannot certify

The gate cannot objectively decide whether a loop grooves, whether a snare fits a genre, whether a melody is memorable, whether a chop is tasteful, whether a sample is original, or whether a pack is commercially useful. Those require listening, musical review and, where applicable, legal/source-rights review.

Additional perceptual checks should be profile-specific: loop seam audition, transient/tail inspection, tempo and key metadata verification, stem alignment, duplicate/near-duplicate detection, mono compatibility and DAW import tests. A manual review item must remain visible in the report; it may not be converted into PASS merely because the waveform passed numeric checks.

## Verification and CI

The CI gate must run:

- the native sample-quality tests;
- the content-factory tests, including full-pack export and read-back;
- the Reaper policy conformance fixture using both the reference interpreter and bytecode VM;
- schema validation for the machine-readable assurance report;
- the existing pack-manifest audit tests.

A check that was skipped, unavailable or not executed is **unverified**, never silently passed.

## Standards references

- [EBU R 128 — Loudness normalisation and permitted maximum level](https://tech.ebu.ch/publications/r128/) is currently listed by EBU as version 5.0 (November 2023). It recommends -23 LUFS for average **programme loudness** and uses Loudness Range and Maximum True Peak descriptors. This is a broadcast programme recommendation, not a per-one-shot or sample-pack loudness target.
- [EBU Tech 3285 — Broadcast Wave Format](https://tech.ebu.ch/publications/tech3285/) specifies BWF v2, based on RIFF/WAVE and including the Broadcast Audio Extension and loudness metadata. A plain PCM WAV is not automatically a BWF delivery.
- [EBU Loudness resources](https://tech.ebu.ch/loudness) list separate supplements for short-form, streaming, radio and cinematic content. Select the appropriate current supplement and delivery contract rather than copying a single LUFS number across asset types.

These references are normative inputs for the relevant profiles. The sample-pack profile above remains an explicit VentuSample delivery policy; its 24-bit PCM and -1 dBTP thresholds are product policy choices, not quotations from EBU R 128 or BWF.
