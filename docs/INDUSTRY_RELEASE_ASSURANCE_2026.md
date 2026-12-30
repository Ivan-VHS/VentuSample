# Ventu Release Assurance 2026 (VRA-26)

**Status:** VRA-26 policy, native WAV analyzer, package scanner, release-report writer and Reaper handoff are implemented in this branch; branch CI is pending. Real cross-DAW/platform evidence and export-UI integration remain separate acceptance items.  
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

## Native scanner and Release Report

The first end-to-end implementation is available in the repository:

- `tools/ventusample_release_analyze.cpp` — native CLI built against the existing VentuSample core. It uses `probeWav()`, `loadWave()` and the existing `analyzeSampleQuality()`; no duplicate signal analyzer is introduced.
- `tools/ventusample_release_scanner.py` — local, offline package scanner. It hashes actual file bytes, inventories the package, invokes the native analyzer on every declared WAV, checks the profile, musical grid, per-asset attestations, documents, a separate second-render directory and compatibility evidence, then writes the Release Report. A missing second render is an unconditional release block.
- `tools/emit_vra26_policy_input.py` — verifies the canonical `report_sha256` and generates a Reaper policy invocation from the report. Reaper independently decides whether the exact collected evidence is admissible.
- `schemas/ventusample.industry-release-manifest.v1.schema.json` — versioned input contract.
- `schemas/ventusample.industry-release-report.vra26.schema.json` — versioned output contract.
- `tests/test_industry_release_scanner.py` — end-to-end tests using real PCM24 WAV fixtures and the native analyzer.

### Package manifest

A release directory contains one `ventusample-release.json` manifest, declared WAV assets, and the referenced license, README and preview. Every asset records its normalized relative path, expected byte size and SHA-256, asset class, musical metadata where applicable, provenance reference, rights record, human audition record and edit-integrity review. Every render also carries a distinct `render_instance_id`, generated for that render instance.

For loops and stems, the scanner calculates the expected frame count from the measured sample rate, BPM, meter and bar count. The actual WAV must match within one frame. One-shots and FX do not receive invented BPM/key requirements.

### Execution

Build the native analyzer:

```sh
cmake -S . -B build -DVENTU_BUILD_TESTS=ON -DVENTU_BUILD_DESKTOP=OFF
cmake --build build --target ventusample_release_analyze --parallel 2
```

Create two independent exports from the same frozen project inputs and seed. They must be separate output directories with distinct `render_instance_id` values:

```sh
# These are produced by the real VentuSample export workflow, not by copying one folder.
ventusample-export --project /path/to/frozen-project --seed 2500 --output /path/to/release-pack
ventusample-export --project /path/to/frozen-project --seed 2500 --output /path/to/replay-pack
```

Scan the first package against the actual second-render directory and write the report outside both packages:

```sh
python tools/ventusample_release_scanner.py /path/to/release-pack \
  --analyzer build/ventusample_release_analyze \
  --replay-directory /path/to/replay-pack \
  --report /path/to/release-pack.vra26-report.json
```

Without `--replay-directory`, the scan writes a `BLOCKED` report and exits with code `3`. A second manifest must identify the same pack/version, seed, profile and per-asset render recipe, carry a different render-instance ID, and declare hashes which the scanner verifies against the second directory's actual file bytes. The second WAV set is then compared byte-for-byte with the first export. A copied folder with the same render-instance ID is rejected.

Generate the Reaper admission source from the report:

```sh
python tools/emit_vra26_policy_input.py /path/to/release-pack.vra26-report.json \
  --output vra26-release-policy.generated.rpr
```

Run the generated policy with the Reaper reference interpreter and bytecode VM from the pinned Reaper checkout. The adapter emits a READY result only when the scanner report was READY and Reaper independently admits every asset and the package tuple.

Exit codes: `0` means READY, `3` means BLOCKED (a report is still written, including malformed-input cases), and `2` means the report could not be written or the invocation itself was invalid.

### Safety and evidence boundaries

The scanner is local and read-only. It rejects symbolic links, non-regular entries, path traversal, missing/unlisted files, duplicate asset names, oversized assets, malformed WAVs, hash mismatches and files that change while being analyzed. It re-hashes both package inventories after native analysis and checks that both manifests and all declared asset bytes remained stable during the scan. The report is atomically written outside both source directories.

The native analysis is the existing deterministic Sample Quality Gate; the peak between samples remains an estimate and is identified as such. The scanner does not claim subjective musical quality. Rights, audition, edit-review and DAW compatibility entries are traceable attestations, not cryptographic proof that a reviewer listened or that a license is legally valid. The replay directory must be a separately produced export with a distinct render-instance ID; the scanner verifies the second directory's manifest, seed, profile, asset recipe and actual WAV hashes, then compares the actual output bytes. The scanner does not launch the generator itself: the export workflow must create the second render from frozen inputs.

The CI workflow creates two disposable PCM24 WAV packs with distinct render-instance IDs, scans the first against the second, generates a Reaper policy source from its Release Report, and executes that generated source through both Reaper engines. This verifies the integration path; it is not a substitute for testing a real commercial pack or the supported DAW matrix.

## Limits and acceptance boundary

VRA-26 can guarantee that a released pack met the declared, machine-checkable profile and recorded its human-review/evidence requirements. It cannot mathematically guarantee musical taste, originality, emotional impact or legal clearance from a boolean alone. Rights claims must point to real source/license records, and a reviewer must actually audition the files.

The scanner and report path are now implemented, but the current branch CI must still pass on the exact final revision before the code is marked verified. The remaining product work before a verified release badge can appear in the desktop UI is:

- invoke the scanner automatically from the actual VentuSample export/release workflow and persist the report beside the pack;
- replace reviewer-entered compatibility attestations with captured import-test artifacts from the supported Linux/Windows DAW and sampler matrix;
- automate a true second render from frozen inputs and seed, then compare the resulting asset-set hash instead of relying on a supplied replay attestation;
- connect license/provenance references to the authoritative source and rights records, retaining human legal review where needed;
- verify native analyzer packaging and end-to-end behavior on the supported Linux and Windows builds.

Until the final branch CI and the real platform matrix pass, VRA-26 is an implemented release-assurance pipeline under verification, not a claim that all current VentuSample exports are already certified. Missing evidence must keep a release in **BLOCKED**, never **READY**.

## References

- AES5-2018 (reaffirmed 2023), preferred PCM sampling frequencies; recommends 48 kHz for origination, processing and interchange: https://www.aes.org/publications/standards/preview.cfm?ID=14
- ITU-R BS.1770-6 (approved 15 December 2026), programme loudness and true-peak measurement algorithms: https://www.itu.int/rec/R-REC-BS.1770-6-202612-I/en
- EBU R 128 v5.0, broadcast programme loudness normalisation: https://tech.ebu.ch/publications/r128/
- EBU Tech 3285 v2, Broadcast Wave Format metadata for broadcast interchange: https://tech.ebu.ch/publications/tech3285/
- Sample-pack workflow practice (24-bit WAV, consistent naming, BPM/key metadata): https://musictech.com/tutorials/tips/tips-on-how-to-make-your-own-sample-pack/
- Example vendor delivery profile (44.1 kHz / 24-bit WAV, loop preparation and tempo-synchronised formats): https://modeaudio.com/support
