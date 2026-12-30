# VentuSample — Signal Quality and Ecosystem Integration v1

**Status:** implementation contract for the configurable offline audio-quality path.

## Canonical export chain

The generator pack renderer owns the audio-domain chain and applies stages in a fixed, inspectable order:

1. Deterministic render from a fixed seed and independent seed domains.
2. Optional stochastic routing, with its configured trigger and deterministic variation seed.
3. Optional Living Audio Enhancement (4x oversampling): warmth, transient punch, stereo width and de-harsh.
4. Optional linked-channel look-ahead true-peak mastering: DC removal, a conservative subsonic high-pass, oversampled peak detection and bounded release.
5. Optional true-peak-aware export normalization using the renderer's four-times windowed-sinc inter-sample peak estimate.
6. Integer-only deterministic TPDF dither when PCM16 or PCM24 is selected.
7. WAV output and a v3 manifest describing the actual encoding, parameters, seeds and measured output.

PCM24 is the default generator-pack encoding. PCM16 remains available for compatibility. IEEE Float32 is available for intermediate/mastering workflows where the next stage should receive floating-point samples without integer quantization. The standalone writeWave API keeps its PCM16 default for source compatibility.

The mastering ceiling is not a loudness target. True-peak limiting prevents overs while preserving the dynamics that remain; it does not promise a particular LUFS value. Integrated LUFS, sample peak, inter-sample peak estimate, RMS, crest, stereo correlation and sample-quality diagnostics remain measurements, not automatic instructions to crush every render.

## Other repository capabilities: what is reused and where

| Repository | Relevant working capability | Ventu integration rule |
|---|---|---|
| Reaper | Canonical cross-repository language/policy router and optional C ABI expression runtime (REAPER_SOURCE_DIR, reaper_ffi) | Keep general orchestration and policy in Reaper; keep audio buffers, DSP order and rendering in Ventu. The optional runtime is not required for audio export. |
| Pytyliki | C11 native DSP library compiled by Ventu (ventusample_pytyliki_dsp) with DSP, spectrum, resampling, audio analysis/loudness and bounded tests | Keep its C ABI boundary and tests. Any replacement or accelerated kernel must pass numerical, spectral, deterministic, stereo, output-format and performance parity before becoming the audio path. A processor inventory or benchmark is not proof of audio quality. |
| DAK | OS/device lifecycle and platform audio-device ownership | DAK may provide device enumeration, permissions and platform timing through an explicit adapter. It must not own or duplicate Ventu's DSP. |
| OPlague | Read-only hardware/driver/package/signature evidence and reviewed device lifecycle operations | Evidence may help diagnose a particular output device; it is not a certification of driver quality and does not alter samples or install drivers as part of a render. |
| SAM | Repository CI, test and merge/release governance | Use CI results as delivery gates; repository governance never substitutes for listening tests or audio measurements. |
| Kaskad | Exact mathematical definitions, assumptions, counterexamples and finite computational evidence | Use it to document and challenge mathematical claims where applicable; do not import unrelated mathematics as an unvalidated sound-processing algorithm. |

The integration boundaries follow Reaper's language work router and Ventu's ecosystem boundary contract. No hardware driver, privileged device write, background capture, real-time callback or unverified SIMD backend is introduced by this change.

## Quality acceptance checks

The format tests exercise PCM16, PCM24 and Float32 pack export through the same generation, Living Audio, mastering and normalization path. They verify the RIFF format tag and bit depth, import the resulting file through Ventu's own bounded WAV decoder, compare frame counts, and check that manifest v3 records the selected format, mastering and output true-peak metadata.

Before a native DSP optimization is promoted, retain a scalar reference and compare deterministic output within an explicit tolerance, then inspect spectral error, peak/true-peak, RMS/LUFS, crest, DC, stereo correlation, mono fold-down and CPU cost on representative machines. Listening review remains necessary for perceived punch, warmth, harshness and stereo stability.

## Scope and honest limits

This is an offline generator/export improvement. It does not claim that higher sample-rate settings create new source detail, that a louder peak means a better sample, or that every external audio interface/driver is validated. The DAW's separately documented PCM16 print path and its real-time-device boundaries are unchanged.
