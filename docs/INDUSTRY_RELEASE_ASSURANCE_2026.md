# Ventu Release Assurance 2026 (VRA-26)

**Status:** policy contract and interpreter/VM conformance tests added; current branch CI is pending. Native package-scanner integration and platform evidence remain separate acceptance items.  
**Owner:** VentuSample owns audio analysis, offline rendering and package evidence; Reaper owns the release policy decision.  
**Contract:** `reaper-ports/v1/sample_pipeline.rpr`  
**Tests:** `reaper-ports/v1/tests/sample_pipeline_test.rpr`

## Why a release assurance system is needed

A clean individual WAV is not the same thing as a releasable sample pack. The existing Sample Quality Gate checks signal properties of one in-memory audio buffer. VRA-26 adds the missing package decision: every asset must have valid technical evidence, its metadata and loop boundaries must match the intended musical content, and the pack must be complete, traceable, repeatable, rights-cleared and manually auditioned.

There is no single universal 2026 specification for every commercial sample pack. Marketplace and customer requirements differ. VRA-26 is therefore a versioned VentuSample house profile with explicit acceptance rules; a customer-specific profile must override it rather than silently weakening the default.

## Default commercial sample-pack profile

| Property | VRA-26 default |
|---|---|
| Container | WAV |
| Encoding | Linear PCM |
| Bit depth | 24-bit |
| Sample rate | 48 kHz default; 44.1 kHz compatibility profile |
| Channels | Mono or stereo, selected per sound |
| Peak integrity | No clipped samples; sample peak must not exceed 0 dBFS |
| Inter-sample headroom | Default house ceiling: estimated peak at or below −1 dBTP |
| DC offset | At or below 0.005 linear |
| Loop metadata | BPM, key or explicit `atonal`, bar count and beats per bar |
| Loop length | Must match the declared musical duration within one sample frame |
| Asset integrity | Verified SHA-256, unique filename, non-empty provenance reference |
| Rights | Explicitly cleared per asset and documented in the pack |
| Human review | Every asset auditioned; automated edit-integrity check passed |
| Compatibility | All assets import in the declared DAW/sampler test matrix |
| Repeatability | Same frozen inputs and seed reproduce the same deliverables and checksums |

The −1 dBTP ceiling and DC threshold are conservative VentuSample house thresholds, not a universal marketplace law. The current Ventu inter-sample peak value is an estimate; it must not be advertised as an ITU-certified true-peak measurement.

Float32 is retained for headroom-preserving working/interchange renders, not silently substituted for the default 24-bit PCM commercial pack. Sixteen-bit export belongs to an explicitly selected compatibility profile, not the default quality profile.

## Asset classes

- **One-shot / FX:** must contain a valid non-silent render, clean edit/tail evidence, no clipping, verified peak/DC checks, provenance, checksum and human audition. BPM/key are not forced onto atonal or non-tempo material.
- **Loop / stem:** all one-shot signal checks apply. BPM, key (or `atonal`), bar count and beats-per-bar are mandatory. The native export/evidence producer supplies the expected frame count for the declared meter; the actual count may differ by no more than one frame. Human audition still checks the loop seam and musical usefulness.
- **Stereo assets:** the mono fold-down RMS ratio must be at least 0.10. This is a conservative cancellation guard, not a universal stereo-width target. Mono assets use a neutral ratio of 1.0.

## Five release gates

1. **Format and structure:** actual file headers are read, not inferred from UI settings. WAV/PCM/24-bit/sample-rate/channel/frame-count facts are collected for every asset.
2. **Signal integrity:** native Sample Quality Gate evidence is present and passing; clipping is zero; DC and estimated inter-sample headroom meet the profile; stereo fold-down is safe.
3. **Musical/edit integrity:** loop duration agrees with BPM, meter and bars within one frame; key/BPM metadata is supplied where applicable; automated boundary/edit checks and a human audition both pass.
4. **Package integrity and provenance:** manifest entries exactly match files on disk; no missing, unlisted or duplicate files; SHA-256 checks pass; each file points to source/licensing evidence; the license, README and preview are present.
5. **Release reproducibility and compatibility:** same seed and frozen inputs reproduce the pack; every asset imports in the declared DAW/sampler matrix; no unresolved asset or package failures remain.

Missing or unknown evidence is a block, never a pass. The release policy returns a deny code for the first failed gate. The CI tests run the contract through both the Reaper reference interpreter and bytecode VM.

## Machine contract

### Profile tuple

`industry_sample_profile_valid(profile)` consumes:

`[profile_id, sample_rate, bit_depth, encoding, container, max_inter_sample_peak_estimate_dbtp, max_dc_offset, min_bpm, max_bpm, require_rights_clearance]`

The v1 identifier is `sample-pack-2026`. Default values are documented above. The profile validator only accepts 44.1 or 48 kHz, 24-bit PCM WAV, bounded peak/DC thresholds and a BPM range from 20 to 400.

### Asset evidence tuple

`industry_asset_admission(asset, profile)` consumes this ordered v1 tuple:

`[file_name, kind, sample_rate, channels, bit_depth, encoding, container, frames, sample_peak_dbfs, inter_sample_peak_estimate_dbtp, clipped_samples, dc_offset, bpm, key_or_atonal, bars, beats_per_bar, expected_loop_frames, sha256, checksum_verified, rights_cleared, human_audition_passed, native_quality_gate_passed, mono_fold_down_rms_ratio, edit_integrity_passed, provenance_ref]`

The values must be measured from the emitted file or produced by a named, versioned verifier. A manifest claim alone is not evidence. Hash verification, rights clearance, audition, native signal-quality pass and edit-integrity pass are explicit fields.

### Pack evidence tuple

`industry_pack_release_admission(profile, assets, pack)` consumes:

`[schema_id, profile_id, asset_count, manifest_entry_count, missing_file_count, unlisted_file_count, duplicate_name_count, checksum_failure_count, rights_failure_count, audition_failure_count, license_present, readme_present, preview_present, deterministic_replay_pass, cross_daw_import_pass, provenance_manifest_complete]`

The gate checks every asset and then checks the package aggregate. The release is admitted only when the asset count equals the manifest count and all failure counts are zero.

## Loudness and delivery-specific profiles

Do not normalize every one-shot or loop to a fixed LUFS number. A short sample may not provide a meaningful gated integrated-loudness result, and different asset classes need different gain behavior. Loudness is measured only when the delivery type defines a target.

For programme masters or broadcast delivery, bind the selected client/platform target and true-peak ceiling to a separate delivery profile. As of 15 December 2026, ITU-R BS.1770-6 is the current in-force algorithm recommendation; the current Ventu loudness implementation documents BS.1770-5 and must not claim BS.1770-6 conformance until its coefficients/algorithm and test vectors have been reviewed and verified. EBU R 128 is a broadcast programme-normalisation recommendation (−23 LUFS), not a sample-pack loudness target.

## Limits and acceptance boundary

VRA-26 can guarantee that a released pack met the declared, machine-checkable profile and recorded its human-review/evidence requirements. It cannot mathematically guarantee musical taste, originality, emotional impact or legal clearance from a boolean alone. Rights claims must point to real source/license records, and a reviewer must actually audition the files.

The Reaper policy contract is executable, and repository workflow coverage is configured for both the reference interpreter and bytecode VM. The exact branch revision must pass those runs before the policy itself can be marked verified. The following product integration remains required before a UI can display a verified release badge:

- a native pack scanner that reads every WAV header and hashes the actual file bytes;
- serialization of per-asset evidence from the native Sample Quality Gate, including an explicit analyzer/version field;
- a loop-grid/edit-boundary verifier that produces expected frames and boundary-integrity evidence;
- a manifest writer/validator that binds every asset to provenance and license records;
- a local release report that stores the profile id, exact tool versions, inputs/seeds, per-asset results, failures and checksums;
- real Linux/Windows build evidence and a DAW/sampler import smoke-test matrix for the supported release targets.

Until those integrations pass, VRA-26 is a verified policy contract, not a claim that all current VentuSample exports are already certified. A missing evidence producer must keep a release in **BLOCKED**, never **READY**.

## References

- AES5-2018 (reaffirmed 2023), preferred PCM sampling frequencies; recommends 48 kHz for origination, processing and interchange: https://www.aes.org/publications/standards/preview.cfm?ID=14
- ITU-R BS.1770-6 (approved 15 December 2026), programme loudness and true-peak measurement algorithms: https://www.itu.int/rec/R-REC-BS.1770-6-202612-I/en
- EBU R 128 v5.0, broadcast programme loudness normalisation: https://tech.ebu.ch/publications/r128/
- EBU Tech 3285 v2, Broadcast Wave Format metadata for broadcast interchange: https://tech.ebu.ch/publications/tech3285/
- Sample-pack workflow practice (24-bit WAV, consistent naming, BPM/key metadata): https://musictech.com/tutorials/tips/tips-on-how-to-make-your-own-sample-pack/
- Example vendor delivery profile (44.1 kHz / 24-bit WAV, loop preparation and tempo-synchronised formats): https://modeaudio.com/support
