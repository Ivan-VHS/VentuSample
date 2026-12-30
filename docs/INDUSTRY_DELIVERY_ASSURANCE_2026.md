# Industry Delivery Assurance 2026

**Status:** executable native delivery gate; profile thresholds are explicit and versioned.  
**Owner:** VentuSample audio/export domain.  
**Policy partner:** Reaper versioned policy and orchestration contracts.  
**Execution:** automatically invoked by the native `generatePack()` path after all final WAV/MIDI files are written; also available as an explicit offline inspection API.

## Purpose

The Industry Delivery Assurance Gate (IDAG) answers one narrow release question:

> Do the actual files in this pack satisfy the selected technical delivery profile, match the pack manifest, pass the configured signal-integrity checks, and carry sufficient redistribution-rights evidence?

It does not claim to certify musical taste, originality, genre fit, artistic quality, commercial success or compatibility with every possible DAW. Those require separate listening, licensing and target-application reviews.

## Production Sample Pack 2026 profile

The default profile is intentionally conservative and predictable:

| Dimension | Default requirement |
|---|---|
| Container | Valid RIFF/WAVE |
| Encoding | Integer PCM |
| Bit depth | 24-bit |
| Sample rates | 44.1, 48, 88.2, 96, 176.4 or 192 kHz |
| Channels | Mono or stereo |
| Pack consistency | Each audio asset matches the pack-declared sample rate |
| Integrity | Actual byte size and SHA-256 match the manifest |
| Audio metadata | Header rate, channel count, frame count and bit depth match the manifest |
| Signal integrity | Existing Sample Quality Gate passes, including no Error-level findings; estimated true peak must not exceed the profile hard ceiling of 0 dBTP |
| Rights | No unknown/restricted assets; redistribution permission must be explicit |
| Evidence | Deterministic ventusample.delivery-receipt.v1.json |

The −1 dBTP value used by the existing analyzer is a headroom warning, not a universal loudness rule. The release profile separately blocks an estimated true peak above 0 dBTP. Both values are recorded in the receipt. The profile can be customized for a named delivery target; a changed profile should receive a new stable profile ID. PCM16 compatibility files and Float32 interchange renders should use separately named profiles rather than being silently accepted as PCM24 production assets.

## Checks performed against real files

1. The manifest is validated for schema, unique identifiers, safe relative paths and valid declarations.
2. Every asset path is resolved and checked against the canonical pack root; escaping symlinks are rejected.
3. The physical file is hashed. Actual SHA-256 and byte size must match the manifest.
4. Every loop, stem and one-shot is parsed with the bounded RIFF/WAVE probe. The real header and frame count are compared with the manifest.
5. Audio payload is decoded in bounded blocks. NaN and infinity in Float32 files are rejected.
6. The decoded audio is passed to the existing VentuSample analyzeSampleQuality implementation. No second peak, DC, loudness or phase analyzer is introduced.
7. Rights metadata is evaluated as a release control. Unknown or restricted rights, missing licence/provenance evidence and absent redistribution permission block release.
8. A deterministic receipt records the pack identity, complete format allowances and safety thresholds, rights evidence, decision, file hashes, actual WAV format, signal measurements and findings.
9. `BatchResult.releaseEligible()` is true only when generation succeeded, the post-render audit ran, the selected profile passed, and the evidence receipt was written. The export UI lists both manifests and the receipt, and visibly warns when a generated preview/interchange pack is not production-ready.

Non-audio pack assets still receive path, byte-size, SHA-256 and rights checks; audio-only checks are not fabricated for MIDI, presets or documentation.

## Loudness is profile-specific

No single LUFS target is forced onto every one-shot, loop or stem. EBU R 128 is a programme-loudness recommendation for broadcast programmes, not a universal peak or loudness target for isolated sample files. A short one-shot may legitimately have no integrated-LUFS measurement; VentuSample's existing analyzer reports that as unavailable rather than inventing a value.

For a video, broadcast, streaming or game-audio delivery, define a separate profile with the recipient's actual integrated-loudness, true-peak, channel-layout and metadata contract. Never transfer a programme target to an isolated sample without a stated requirement.

## Architecture and ownership

- **VentuSample** owns audio-file access, WAV parsing, bounded decoding, DSP measurement, sample quality analysis, manifests, rights records and final release evidence.
- **Reaper** remains the canonical owner of versioned policy/orchestration contracts and cross-project conformance fixtures. It does not become a second audio decoder or DSP engine.
- **Existing analyzers are reused:** probeWav, pack::validate, pack::sha256File and analyzeSampleQuality.
- **No destructive repair occurs.** The gate only inspects. A corrected file must be rendered separately and audited again. A pack made from an external source sample receives an unresolved-rights record by default, so it cannot be marked redistributable until the applicable rights are resolved.

## Build and test

~~~
cmake -S . -B build -DVENTU_BUILD_DESKTOP=OFF -DVENTU_BUILD_TESTS=ON
cmake --build build --target ventusample_delivery_assurance_tests --parallel 2
ctest --test-dir build -R ventusample-industry-delivery-assurance-2026 --output-on-failure
~~~

The fixture tests real PCM24 WAV bytes, stable receipts, stale manifest metadata, altered hashes, unresolved rights, digital silence and rejection of PCM16 under the PCM24 production profile. The generator integration test additionally verifies that a native 48 kHz PCM24 export is audited after rendering and that the resulting receipt and release manifest exist.

## Release rule

A pack is release-ready under this profile only when inspectPack(...).passed == true and its evidence receipt has been written successfully. A missing check, unsupported encoding, unresolved path, failed digest, metadata mismatch or Error-level signal-quality finding is a release blocker.

This is a technical conformance decision for the selected profile, not an external certification or a promise of subjective artistic quality. The true-peak value is VentuSample's existing inter-sample estimate, not a third-party certified measurement. The receipt is a deterministic audit snapshot, not a cryptographic signature. Any change to an asset after the audit invalidates that snapshot; run `inspectPack` again immediately before external publication and distribute the exact bytes whose hashes are recorded in the passing receipt.
