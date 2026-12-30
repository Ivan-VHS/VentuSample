# Ventu ProSpec 2026

**Status:** Reaper policy and conformance fixture added; native producer integration remains an explicit gate.  
**Primary workstream:** Domain & Integration Engineering  
**Policy language:** Reaper (.rpr)  
**Audio/DSP owner:** VentuSample C++20/C11 offline engine

## Purpose

Ventu ProSpec 2026 is a fail-closed quality and release policy for generated audio assets and complete packs. It consumes normalized evidence produced by VentuSample after every file has been written and reopened. Reaper validates that evidence, enforces the selected delivery profile, checks pack completeness and provenance, and builds a machine-readable release attestation.

It does not process audio samples, decode WAV files, run DSP, write files, or grant filesystem/network permissions. Those operations remain with the VentuSample engine and its explicit host adapters.

## Industry references

- **ITU-R BS.1770-6 (12/2026)** is the current in-force recommendation for programme loudness and true-peak measurement, approved on 15 December 2026. BS.1770-5 is superseded. The ProSpec policy accepts only evidence explicitly measured using the BS.1770-6 method when a profile requires the true-peak or loudness measurement.
- **EBU R 128 v5** is a broadcast-programme loudness recommendation, not a universal target for one-shots, loops, stems, or music packs. The broadcast profile uses the R 128 programme target of −23 LUFS, a ±1 LU production tolerance, and a maximum true peak of −1 dBTP.
- **EBU Tech 3285 BWF v2** defines the Broadcast Wave Format and its broadcast audio extension. BWF and its loudness metadata are mandatory only for the broadcast profile.
- Streaming services and client deliveries do not share one universal loudness target. The streaming profile therefore requires an explicit target instead of silently imposing −14 LUFS.

Official references:
- ITU-R BS.1770-6: https://www.itu.int/rec/R-REC-BS.1770-6-202612-I/en
- EBU R 128: https://tech.ebu.ch/publications/r128
- EBU Tech 3285: https://tech.ebu.ch/publications/tech3285

## Reaper surfaces

- Policy: integrations/reaper/prospec_2026.rpr
- Executable fixture: integrations/reaper/prospec_2026_tests.rpr
- Attestation schema: schemas/ventusample.release-attestation.v1.schema.json
- CI: .github/workflows/ventusample-prospec-2026.yml

The policy uses versioned positional records. Keep their field order stable; incompatible changes require a new schema identifier.

### Profile record

ventusample.prospec-profile.v1 has 25 fields, in this order:

| Index | Field |
|---:|---|
| 0 | Schema ID |
| 1 | Profile ID |
| 2–4 | Required sample rate (0 = any), channels (0 = any), encoding |
| 5–9 | True-peak ceiling, maximum DC offset, duration range, minimum technical score |
| 10–13 | Require BS.1770-6 true peak, require LUFS, target LUFS (−120 = no target), tolerance |
| 14–18 | Require BWF, BWF loudness metadata, post-export reopen, valid metadata, SHA-256 |
| 19–24 | Require loop continuity, maximum seam jump, musical metadata, expected BPM (0 = not fixed), BPM tolerance, stem alignment |

Built-in profiles: one_shot_pro, loop_pro, stem_pro, music_master, broadcast_delivery, and cinematic_sfx. All built-in profiles require BS.1770-6 true-peak evidence. Short one-shots do not require integrated LUFS.

### Asset evidence record

ventusample.asset-quality-evidence.v1 has 35 fields:

| Index | Field |
|---:|---|
| 0–7 | Schema, relative path, asset kind, sample rate, channel count, encoding, frame count, duration |
| 8–14 | Sample peak, true peak, RMS, DC offset, clipped sample count, stereo correlation, mono fold-down RMS ratio |
| 15–18 | LUFS available, integrated LUFS (−120 when unavailable), true-peak method, loudness method |
| 19–23 | Reopened after export, metadata valid, SHA-256, BWF present, BWF loudness metadata present |
| 24–28 | Loop continuity measured, loop boundary jump in dBFS, BPM (0 when unknown), musical key, musical metadata valid |
| 29–34 | Technical score, signal error count, stem group ID (empty when not a stem), timeline start frame, measurement revision, producer-confirmed safe relative path |

The native producer must emit this record only after closing and reopening the final file. The path list must be normalized and relative to the pack root. The checksum must be calculated from the final bytes. true_peak_method and loudness_method use the literal itu-r-bs.1770-6 only after the corresponding implementation has passed the BS.1770-6 reference tests; an interpolated estimate is not relabelled as a conforming measurement.

### Pack receipt

ventusample.pack-receipt.v1 has 12 fields:

[schema, seed, renderer_id, renderer_revision, parameter_set_sha256, manifest_sha256, manifest_valid, source_rights_status, replay_status, replay_method, output_asset_count, receipt_sha256]

The source-rights status is one of owned, licensed, public_domain, not_applicable, unknown, pending, or restricted. Unknown or pending rights hold the release; restricted rights fail it.

Replay status is one of not_run, exact_match, within_tolerance, mismatch, or not_reproducible. A mismatch fails. A replay that was not run or only matched within tolerance produces a warning, not an unqualified PASS.

## Decision semantics

| Status | Meaning |
|---|---|
| PASS | Every declared asset is present, reopened, measured and compliant; receipt and provenance are valid. |
| PASS_WITH_WARNINGS | Mandatory gates pass, but exact replay was not performed / was within tolerance or a non-blocking stereo warning exists. |
| HOLD | Evidence is missing, unverified, malformed, or the manifest and delivered file inventory do not reconcile. |
| FAIL | A measured requirement is violated: clipping, true-peak limit, DC, silence, phase cancellation, loop discontinuity, wrong loudness/tempo, misaligned stems, invalid manifest, restricted rights, or failed replay. |

A score cannot override a HOLD or FAIL. The score is the native technical score, not a measure of musical taste or originality.

The pack audit compares the manifest's expected audio paths with delivered audio paths and per-file evidence. It rejects duplicate records, missing files, undeclared files, missing checksums and incomplete provenance. When stem alignment is required, stems in the same group must agree on sample rate, channels, frame count and timeline start frame.

## Integration contract required from VentuSample

The native producer is responsible for:
1. Enumerating every exported audio file, including all CineForge Dry/Wet/Attack/Body/Tail files and previews that belong to the pack.
2. Closing each file, reopening it through the bounded WAV reader, and measuring the **exported bytes**, not only the pre-export in-memory buffer.
3. Running Sample Quality Gate against the reopened samples and populating the asset record with the actual measurements and measurement revision.
4. Recording each output's SHA-256, the renderer revision, seed, parameter-set digest, manifest digest and source-rights disposition.
5. Passing the complete expected path list, delivered audio path list, all asset records and the pack receipt to Reaper's audit_pack.
6. Publishing release_attestation.json only after the audit has run.

The current Sample Quality Gate documents its inter-sample peak result as an estimate rather than BS.1770-6 conformance evidence. Such a record must remain on HOLD until the native metering implementation is upgraded and validated. The Reaper policy intentionally does not convert the estimate into a standards claim.

The current commit adds the Reaper policy, schema, fixture and CI conformance job. It does **not** yet add the C++ producer-side post-export adapter to creative_pack.cpp / CineForge. Until that adapter supplies every required field and invokes the Reaper policy in the actual pack-release path, this system is an executable policy gate—not an end-to-end release guarantee for generated packs.

## Verification

From the Reaper checkout:

~~~sh
python -m reaper --check integrations/reaper/prospec_2026.rpr
python -m reaper --check integrations/reaper/prospec_2026_tests.rpr
python -m reaper integrations/reaper/prospec_2026_tests.rpr
python -m reaper --engine vm integrations/reaper/prospec_2026_tests.rpr
~~~

The dedicated GitHub Actions workflow runs the reference tree-walk and VM checks against a pinned Reaper revision and validates the attestation JSON Schema.
