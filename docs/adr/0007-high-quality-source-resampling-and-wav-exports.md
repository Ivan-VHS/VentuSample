# ADR-0007: High-quality source resampling and WAV pack exports

- **Status:** Accepted
- **Date:** 2026-12-25
- **Scope:** offline source-chop renderer, generator WAV export, pack manifest compatibility

## Context

The source-chop path used linear interpolation for both sample-rate conversion and pitch shifts. Linear interpolation does not provide an adequate anti-alias filter when source material is downsampled; energy above the destination Nyquist frequency can fold into the audible band. The WAV writer already supported PCM24 and IEEE Float32, but the primary sample-pack generator did not expose those formats and always labelled output as PCM16 in manifest v2.

## Decisions

1. Replace source-chop linear interpolation with deterministic Blackman-windowed sinc resampling. Scale the kernel support with the downsampling ratio, use a conservative low-pass cutoff before decimation, normalize edge weights, and retain the existing source slice order, event grid, fade envelope and seed domains.
2. Keep WavSampleFormat::Pcm16 as the C++ Parameters default so existing API consumers and old scripts keep their byte-format contract.
3. Expose PCM16, PCM24 and Float32 in the desktop generator, with PCM24 selected for new desktop sessions. TPDF dither remains deterministic for integer PCM and is rejected for Float32.
4. Preserve manifest v2 as the PCM16 schema. PCM24 and Float32 generator packs use manifest v3; its audio_format value must match the actual WAV encoding. Consumers must not infer audio format from a filename.
5. Keep mastering and loudness measurement in the existing offline pipeline. Do not add a new limiter or loudness target as part of file-format selection.

## Consequences

- PCM24 and Float32 packs retain more render precision than PCM16. Float32 is intended for further processing and preserves values outside the nominal [-1, +1] range; PCM24 is the general high-quality integer interchange format.
- Larger bit depth does not create new musical detail that was not present in the float render, and it is not a substitute for source quality, arrangement, mastering or listening review.
- The wider sinc kernel costs more CPU during source-chop rendering, especially for large downsampling ratios, but work remains offline and deterministic.
- Pack consumers must support v3 before consuming PCM24/Float32 packs. Existing v2 readers continue to receive PCM16 when that format is selected.

## Verification

- Compare a passband source tone with an above-Nyquist source tone after 96 kHz to 22.05 kHz source-chop resampling.
- Verify repeated renders with identical inputs remain sample-identical.
- Verify PCM16, PCM24 and Float32 file headers against manifest audio_format values.
- Validate v2 and v3 pack manifests against their respective JSON Schemas.
- Run the portable CMake build, CTest suite and git diff --check.
