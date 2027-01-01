# Offline mastering and quality print

VentuSample's generated-pack workflow now uses a quality-first finishing profile by default. It remains a controlled offline print chain, not a replacement for a full mastering suite or a claim of loudness-standard certification. The generator UI exposes switches for mastering, Living Enhancement, True-Peak normalization and WAV bit depth.

## Pack signal path

For each generated variation, the deterministic pack path is:

1. Per-channel DC removal (optional).
2. A second-order Butterworth high-pass filter (0 Hz disables it; default 25 Hz).
3. Input gain trim.
4. An optional first-order ADAA soft saturator. It uses the antiderivative of `tanh()` between adjacent samples to reduce nonlinear alias products without allocating an oversampled audio buffer. Drive and wet mix are independent; a zero wet mix is a transparent bypass.
5. A stereo-linked lookahead limiter. Its detector uses a windowed-sinc interpolator at 2×, 4× or 8× to estimate inter-sample peaks. A monotonic peak window supplies lookahead, and a smoothed release restores gain between peaks.
6. A final true-peak recheck and small linked safety trim if the time-varying gain envelope still leaves an overshoot.

The default pack profile enables Living Enhancement, linked true-peak mastering and true-peak normalization, and prints PCM24 stereo. Each stage can be disabled from the generator UI or through `ventu::Parameters`. A producer can still choose PCM16 for compatibility or Float32 for a floating-point hand-off.

## API

`ventu::Parameters` defaults to:

~~~cpp
ventu::Parameters parameters;
parameters.masteringEnabled = true;
parameters.livingEnhancementEnabled = true;
parameters.normalizePeak = true; // pack path uses the 8× true-peak estimator
parameters.targetPeakDbfs = -1.0; // UI labels this as dBTP
parameters.exportFormat = ventu::WavSampleFormat::Pcm24;
const auto pack = ventu::generatePack(parameters, outputFolder);
~~~

For a custom mastering profile, use the overload that accepts `MasteringOptions`:

~~~cpp
#include "mastering.hpp"

ventu::MasteringOptions mastering;
mastering.enabled = true;
mastering.removeDc = true;
mastering.highPassHz = 25;
mastering.inputGainDb = 0.0;
mastering.ceilingDbtp = -1.0;
mastering.lookaheadMs = 5.0;
mastering.releaseMs = 80.0;
mastering.oversampling = 8;
mastering.saturationDrive = 1.6;
mastering.saturationMix = 0.15;
mastering.normalizeIntegratedLoudness = true; // opt-in only
mastering.targetIntegratedLufs = -16.0; // user-selected target, not Apple certification
mastering.maxLoudnessGainDb = 9.0;
mastering.maxIntegratedGainDb = 9.0;
mastering.maxIntegratedCutDb = 24.0;

const auto result = ventu::generatePack(parameters, outputFolder, nullptr, mastering);
~~~

The mastering pass is disabled by default, so existing callers and existing PCM16 pack behavior remain unchanged. With generated packs, enabling mastering maps the existing Saturation control to a conservative ADAA drive/mix and selects 8× peak detection; callers that pass explicit `MasteringOptions` retain full control. The Unified Audio Workstation's mastering switch uses a restrained warm profile (20 Hz subsonic filter, −1 dBTP ceiling, 8× detection and 15% ADAA mix). Its export dialog now defaults to PCM24 with deterministic TPDF dither and also offers Float32 and legacy PCM16. Invalid options or non-finite input fail the export before a mastered file is written. The source buffer is not modified on validation or processing failure.

## Processing bounds

| Control | Accepted values |
|---|---:|
| Input gain | −24…+24 dB |
| High-pass | 0 Hz (off) to less than 0.45 × sample rate |
| True-peak ceiling | −12…−0.1 dBTP |
| Lookahead | 0…20 ms |
| Release | 1…1000 ms |
| Oversampling | 2×, 4× or 8× |
| Saturation drive | 1…8 |
| Saturation wet mix | 0…100% |
| Input | 8–192 kHz, 1–8 channels, at most 20 million frames |

All processors reject non-finite input. Living enhancement is processed in bounded chunks and commits audio only after the offline pass succeeds. The linked limiter applies the same gain to every channel, so a stereo peak does not pull the image off-centre.

## Evidence and limits

The pack manifest records the output encoding, seed domains, gated integrated LUFS where the render is long enough, sample peak, RMS, crest, stereo measurements and mastering gain/true-peak evidence. The true-peak estimator is a documented windowed-sinc estimate; it is not represented as an ITU-R BS.1770 true-peak certification. Integrated LUFS is reported on valid full-length material even when normalization is disabled. Optional integrated-LUFS normalization is explicitly opt-in through `MasteringOptions::normalizeIntegratedLoudness`; it is bounded by `maxLoudnessGainDb`, `maxIntegratedGainDb` and `maxIntegratedCutDb`. The default target of −16 LUFS is a user preference, not an Apple requirement or certification claim. Short one-shots and gated silence retain an unavailable measurement rather than receiving a fabricated value. This does not claim EBU R128 programme compliance.

PCM quantization and dither occur after the floating-point processing chain. The reported true-peak target is calculated before final integer quantization; the final quantized file can differ by less than the quantizer step. The separate direct `writeWave()` API remains backward-compatible and defaults to PCM16.

## Explicitly not included

This mastering slice records gated integrated LUFS (BS.1770-5) in the pack manifest after the mastering pass. The ADAA stage is a restrained harmonic shaper, not a substitute for multiband compression, dynamic EQ, reference matching or loudness-range control. First-order ADAA reduces aliasing; it is not a claim of mathematically alias-free nonlinear processing. Loudness-range gating and noise shaping remain outside this mastering stage. Integrated loudness targeting is available only when explicitly enabled; it is not silently applied to existing calls. The separate mastering report carries the interpolated true-peak estimate. TPDF dither remains a final integer-PCM quantization step and is never applied to Float32 export.
