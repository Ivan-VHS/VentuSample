# Engineering Standard 2027 — VentuSample adoption

**Baseline:** [Ivan-VHS Engineering Standard 2027](https://github.com/Ivan-VHS/Reaper/blob/main/.github/ENGINEERING_STANDARD_2027.md), v1.0, 2026-12-28. This file supplements `AGENTS.md`, the offline audio/DSP scope and the existing language-fabric contracts.

## Repository-specific acceptance rules

1. Keep VentuSample an offline audio/DSP product. Do not add live hardware audio, generic DAW hosting, device drivers or background capture as a side effect of a broad “hardware” request.
2. Preserve current C++20/C11 DSP sources as the declared domain exception until a Pytyliki replacement passes numerical, audio, performance and output-parity gates through an explicit ABI.
3. Pin sample rate, channel layout, sample format, bit depth, block size, seed, render settings and normalization policy in versioned project/pack contracts.
4. Use deterministic golden fixtures for DSP kernels and rendered packs. Specify tolerances for floating-point output and use listening/inspection evidence for perceptual claims.
5. Test clipping, denormals, silence, DC offset, NaN/Inf input, channel mismatch, truncated media, invalid metadata and extreme durations.
6. Make offline rendering bounded and cancellable. Keep file writes atomic and never report a pack as complete until its manifest and output files validate.
7. Preserve sample/loop provenance, license terms, author credits and source checksums. Do not silently replace user media or alter source assets.

## Existing verification and first improvements

- Recursive tree snapshot: **1,639 entries**; **102** workflow definitions.
- The primary CI separates Python contracts from the native engine. Preserve that separation; require actual C++20 build and audio/DSP golden checks for changes that affect product output.
- Audit the large workflow inventory for repeated validation, stale action refs and inconsistent toolchain versions. Avoid introducing a second DSP controller in another language.

## GitHub protection gap observed

The active API-visible main ruleset contains only a branch-deletion prohibition. It does not itself declare PR requirements, required status checks or a non-fast-forward prohibition. Classic branch protection could not be read by the connected integration (HTTP 403), so separate protection remains unverified.

**Required settings follow-up:** require PRs, block force-push and require the real native-engine and contract checks on `main`. Do not use a Python contract pass as a substitute for DSP build/output evidence.
