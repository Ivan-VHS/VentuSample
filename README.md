# VentuSample

<p align="center"><strong>DETERMINISTIC SAMPLE ENGINE / MULTITRACK WORKSTATION</strong></p>
<p align="center">[English (US)](README.md) · [Українська](README.uk.md) · [Русский](README.ru.md) · [简体中文](README.zh-CN.md)</p>
<p align="center"><sub>SOVEREIGN EDITION 2027</sub></p>

## 1. 🜏 ONTOLOGICAL CONTRACT

VentuSample is a deterministic audio-production instrument: procedural sample creation, multitrack arrangement, routing, mixing, and offline PCM delivery share one inspectable session path.

## 2. ⚔️ SOVEREIGNTY DECLARATION

Core generation and offline rendering are local-first. The portable core uses CMake; the Qt workstation and optional VST3 hosting add platform/SDK dependencies. No cloud account is required for the documented offline render path. This does not claim every live audio device is dependency-free.

## 3. 🩸 BLOOD PACT SPEC

- Preserve generation seed and source provenance.
- Keep source material, session state, and rendered deliverables distinct.
- Avoid clipping and verify the exported PCM file.
- Keep VST3 hosting conditional on the official SDK.
- Do not claim real-time latency or device compatibility without host tests.

## 4. 🔮 STAGE Ω ROADMAP

Current: deterministic samples, multitrack session model, offline PCM16 WAV render. Next: stronger session interchange, render reproducibility, and measured audio QA. Ω: a portable production core with verifiable stems and repeatable render manifests; live-device support remains separately gated.

## 5. ⚙️ BOOTSTRAP CHAIN

The portable core is built with CMake; the Qt workstation is a separate profile. Optional VST3 requires the official Steinberg SDK. This is not a self-compiling C89 bootstrap.

~~~sh
cmake --preset portable-release
cmake --build --preset portable-release --parallel 2
ctest --preset portable-release
~~~

## 6. 🛡️ THREAT MODEL MATRIX

| Threat surface | Control / response | Limit |
|---|---|---|
| Clipping / destructive render | Check levels, bounded render settings, and the exported file. | Mixer visuals alone do not prove audible quality. |
| Non-reproducible generation | Record seed, parameters, source files, sample rate, channels, and revision. | Different inputs/settings invalidate direct comparison. |
| Unlicensed plugin or media asset | Preserve SDK/asset notices and verify redistribution rights. | VST3 hosting depends on official SDK terms. |

## 7. 📐 CONFORMANCE VECTORS

Run the portable CMake build and CTest; inspect PCM16 WAV metadata and listen to the render. This command sequence is a verification route, not a blanket real-time audio certification.

~~~sh
cmake --preset portable-release
cmake --build --preset portable-release --parallel 2
ctest --preset portable-release
~~~

These commands define the conformance route, not a universal pass-rate promise. Check CI for the exact commit.

## 8. 🗣️ ERROR DIALECT

Preserve operation, source path, preset/seed, render settings, and native error output. No stable public numeric DSP error registry is claimed here; do not invent one.

Preserve subsystem, operation, input context, native error details, and actionable recovery guidance. Stable codes appear only where defined; no registry is invented.

## 9. 🧬 ABI / TYPE ALGEBRA

Audio/session data, WAV media, routing state, and plugin hosting are distinct contracts. The documented offline export is PCM16 WAV. Optional VST3 hosting depends on the official Steinberg SDK; no universal plugin ABI guarantee is implied.

## 10. ⏳ TEMPORAL ANCHOR

- **Anchor date:** 2026-12-28
- **Baseline commit:** `fa47d999135ee55dd77134e3bf98c076706c21ee`
- **Git tree object:** `fd8eb399464c7c22fedbe68098c855189a0dc5b9`
- **Digest semantics:** native Git object ID; not SHA-3 and not a release signature.

The commit and tree IDs identify the exact baseline snapshot for this README revision. They are native Git object IDs, not a fabricated SHA-3 digest or a signed-release claim.

## 11. 🎭 AESTHETIC ARCHETYPE

Dark Architect / Studio Hardware: graphite control surfaces, restrained champagne/brass accents, aligned meters, tactile transport, and focus on the audio canvas. No fake analog meters or simulated device status.

## 12. 🔄 ECOSYSTEM SYMBIOSIS

VentuSample supplies mastered WAV/stem material to DIND workflows. Noi owns playback and review, not audio mastering. Reaper contracts may describe hand-off metadata; they do not replace the audio engine.

## 13. 🪦 ANTI-PATTERNS GRAVEYARD

No zero-latency claim. No universal driver support. No VST3 SDK redistribution without permission. No collapsing source/session/render into one opaque file. No audio-mastering responsibility delegated to Noi.

## 14. 📜 LICENSE AS COVENANT

Apache License 2.0. Preserve LICENSE and third-party notices. Steinberg SDK, plugins, sample packs, recordings, and bundled media retain separate license terms.

## 15. ✍️ AUTHORIAL SIGNATURE

Repository owner / maintainer handle: `Ivan-VHS`. No personal GPG fingerprint is asserted. Verify commit signatures through GitHub metadata.

**Maintainer seal:** Ivan-VHS · VentuSample · Sovereign Edition 2027

---

<p align="center"><sub>Cold clarity. Explicit boundaries. Verifiable claims.</sub></p>
