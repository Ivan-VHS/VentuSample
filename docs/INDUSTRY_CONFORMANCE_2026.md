# Industry Conformance Gate 2026

**Status:** implemented as a repository-local Python delivery gate and versioned profile.  
**Entry point:** `tools/industry_conformance_2026.py`  
**Profile:** `profiles/industry-2026.sample-pack.v1.json`

## What this guarantees

The gate makes the declared sample-pack delivery profile executable. It checks the actual WAV bytes, not only the JSON manifest:

1. The pack is a valid `ventusample.pack.v3` manifest from the native generator. Historical v2 packs remain readable through the compatibility path; new exports must include the automatic signal-quality and remediation receipts and pass `ventusample_pack_audit.py`.
2. Every declared asset exists, is a regular file inside the pack directory, and has a unique safe filename. Undeclared WAVs and missing assets block delivery.
3. The WAV is parseable RIFF/WAVE with consistent chunk bounds, sample rate, channels, sample format, bit depth, data length and frame count.
4. Measured sample peak and RMS agree with the manifest within the profile tolerance.
5. Every asset receives a SHA-256 digest in the conformance report.
6. Digital full-scale plateaus, excessive DC offset, suspicious mono fold-down and loop-boundary jumps are either auto-corrected by the native render path or hard-blocked by the final gate.
7. Loop targets are checked against the declared BPM, bar count and rendered frame count. One-shot kits are not forced to have loop duration.
8. Native procedural outputs receive automatic first-party provenance. Imported source samples require machine-readable source-license and derivative permissions; missing or invalid rights data blocks commercial output automatically.

The report also includes `reaper_policy_projection`, a stable six-value projection consumed by Reaper's `sample_pack_release_decision` contract: `[status, technical_status, commercial_release_eligible, blocked_count, warning_count, rights_status]`. Reaper remains the policy decision layer; VentuSample owns audio inspection, deterministic correction and final evidence generation.

The report has two outcomes only:

- **PASS** — the final files satisfy the technical profile and the source-provenance policy.
- **BLOCKED** — malformed manifest/media, mismatch, unsafe path, unsupported format, unresolved warning, missing source-license data or hard technical violation.

There is no REVIEW state, human approval queue or listening gate. The exit codes are 0 (PASS) and 2 (BLOCKED). The Reaper projection retains a warning counter for telemetry, but any unresolved warning blocks release. The report is written as `ventusample.industry-conformance-report.v1`.

## Default delivery profile

The native generator now emits `ventusample.pack.v3`. The gate retains read compatibility for historical v2 packs while enforcing the full v3 contract for new output. Each v3 file must carry a converged signal-quality report and automatic-remediation receipt; a missing or failed receipt blocks export. The `sample-pack-2026-pcm24` profile requires stereo PCM24 WAV at 44.1, 48 or 96 kHz. 48 kHz is the preferred default; the profile does not encourage pointless upsampling. The rules are intentionally explicit and revisioned. A client-specific delivery contract should be represented by a separate profile rather than silently changing the default.

This profile is based on broad DAW interoperability: for example, Ableton Live documents support for mono/stereo WAV, 24-bit PCM and 32-bit float, and sample rates up to 192 kHz. VentuSample's distributable profile is narrower by choice: stereo PCM24 is the current default delivery contract, while Float32 remains an intermediate workflow format. This is a compatibility baseline, not a statement that one exact format is mandated by every publisher or DAW.

## Loudness and true peak are separate profiles

**Do not normalize every one-shot or sample loop to one LUFS number.** Short one-shots often do not produce a meaningful integrated-loudness measurement, and sample-pack buyers need useful dynamics and headroom. The sample-pack profile therefore imposes no integrated-LUFS target.

The current loudness implementation documented in the project references ITU-R BS.1770-5. ITU published BS.1770-6 on 15 December 2026 and lists it as in force, with BS.1770-5 superseded. Therefore this gate does not represent VentuSample's current loudness analyzer or manifest metadata as BS.1770-6 compliant. A dedicated v6 implementation and conformance fixtures are required before claiming that status.

EBU R 128 is a **programme/broadcast** recommendation with a −23 LUFS average programme loudness target. Separate EBU production guidance addresses true-peak delivery limits (commonly −1 dBTP for linear broadcast workflows); the exact ceiling belongs to the broadcaster's delivery contract. Neither value is a universal requirement for individual kicks, snares, one-shots or commercial sample packs. Create a separate programme-delivery profile and use a verified BS.1770/EBU-mode meter when delivering broadcast programme audio.

The native render path uses an 8× windowed-sinc true-peak estimator for linked limiting and remeasurement. The separate Python byte-level gate does not independently certify BS.1770-6 true peak; the manifest field is identified as an internal generator measurement. A broadcast profile must use a verified BS.1770-6/EBU Tech 3341 measurement implementation and calibrated fixtures.

## Platform-specific delivery profiles

There is no single package layout accepted by every marketplace. Loopmasters documents several different delivery formats (including ZIP/Main with WAV/Rex content, Apple Loops, Ableton Live Packs and WAV Loop Packs) and asks customers to check each pack's contents. Splice's own-loop upload path has a narrower contract: 1, 2, 4 or 8 bars, under 30 seconds, under 10 MB, mono or stereo, and a listed set of audio containers and PCM formats. Those are platform-specific requirements, not universal sample-pack rules. Add separate versioned profiles for each target rather than weakening the common profile or treating one marketplace's limits as industry law.

## Rights and distribution

A technically clean WAV does not prove that an imported source sample can be redistributed. Native procedural output with no imported source receives first-party provenance automatically. An imported source must have a machine-readable source record in ventusample.rights-attestation.v1, including license/source reference, redistribution permission and derivative permission. Missing data blocks the commercial export immediately; it does not create a human review state.

The gate validates the declared rights metadata and exact asset/source mapping. It cannot independently establish legal ownership or adjudicate the truth of a license claim, and it does not create a legal opinion or cryptographic signature. Original source files and license records remain part of the project evidence.

## Run

From the repository root:

```bash
python tools/industry_conformance_2026.py path/to/exported-pack
python tools/industry_conformance_2026.py path/to/exported-pack \\
  --rights-attestation path/to/rights-attestation.json \\
  --report path/to/conformance-report.json
python -m unittest discover -s tests -p "test_industry_conformance_2026.py" -v
```

The first command passes for native procedural packs with no imported source. For a pack containing an imported source sample, missing rights metadata returns BLOCKED. There is no manual-review exit code.

## Boundaries

This is a measurable technical/delivery gate, not an automated listener. It cannot certify musicality, originality, genre authenticity, taste, emotional impact, arrangement quality or the legality of third-party content. Its true-peak field is explicitly not a BS.1770-6 certification. A successful result means that the actual pack passed this versioned project profile—not that every possible distributor or customer contract has been met.

## Reference sources

- [ITU-R BS.1770 current recommendation](https://www.itu.int/rec/R-REC-BS.1770/en) — BS.1770-6 is the December 2026 in-force version; BS.1770-5 is superseded.
- [EBU R 128](https://tech.ebu.ch/publications/r128/) — programme loudness recommendation and its −23 LUFS target.
- [Splice: uploading your own loop to Stacks](https://support.splice.com/en/articles/9326296-how-do-i-build-a-new-stack-using-my-own-loop) — platform-specific loop length, duration, file-size and format constraints.
- [Loopmasters: About Formats](https://help.loopmasters.com/hc/en-us/articles/27012746028572-About-Formats) — examples of different marketplace delivery formats.
- [Loopmasters: What Exactly Am I Purchasing?](https://help.loopmasters.com/hc/en-us/articles/27012731441692-What-Exactly-Am-I-Purchasing) — sample-pack purchase conveys a license, not ownership of the source sounds.
