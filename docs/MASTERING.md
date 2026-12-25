# Offline mastering

VentuSample exposes an opt-in offline mastering stage for generated sample packs. It is a controlled finishing pass, not a replacement for a full mastering suite.

## Signal path

When enabled, the stage runs after the existing generator and stochastic DSP path, and after the optional legacy sample-peak normalization:

1. Per-channel DC removal (optional).
2. A second-order Butterworth high-pass filter (0 Hz disables it; default 25 Hz).
3. Input gain trim.
4. An optional first-order ADAA soft saturator. It uses the antiderivative of `tanh()` between adjacent samples to reduce nonlinear alias products without allocating an oversampled audio buffer. Drive and wet mix are independent; a zero wet mix is a transparent bypass.
5. A stereo-linked lookahead limiter. Its detector uses a windowed-sinc interpolator at 2×, 4× or 8× to estimate inter-sample peaks. A monotonic peak window supplies lookahead, and a smoothed release restores gain between peaks.
6. A final true-peak recheck and small linked safety trim if the time-varying gain envelope still leaves an overshoot.

The limiter links all channels: a stereo peak reduces both channels by the same amount, preserving the stereo balance. Processing is offline and deterministic.

## API

The existing three-argument generatePack overload remains unchanged. To request mastering, use the new overload:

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

const auto result = ventu::generatePack(parameters, outputFolder, nullptr, mastering);
~~~

The mastering pass is disabled by default, so existing callers and existing PCM16 pack behavior remain unchanged. With generated packs, enabling mastering maps the existing Saturation control to a conservative ADAA drive/mix and selects 8× peak detection; callers that pass explicit `MasteringOptions` retain full control. The Unified Audio Workstation's mastering switch uses a restrained warm profile (20 Hz subsonic filter, −1 dBTP ceiling, 8× detection and 15% ADAA mix). Its export dialog now defaults to PCM24 with deterministic TPDF dither and also offers Float32 and legacy PCM16. Invalid options or non-finite input fail the export before a mastered file is written. The source buffer is not modified on validation or processing failure.

## Bounds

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

Each mastered file receives an additional manifest object with input/output estimated true peak, maximum limiter gain reduction and DC-offset measurements. The estimate uses the documented windowed-sinc interpolator; it is not presented as an ITU-R BS.1770 compliance certificate.

## Explicitly not included

This mastering slice records gated integrated LUFS (BS.1770-5) in the pack manifest after the mastering pass. The ADAA stage is a restrained harmonic shaper, not a substitute for multiband compression, dynamic EQ, reference matching or loudness-range control. First-order ADAA reduces aliasing; it is not a claim of mathematically alias-free nonlinear processing. LUFS targeting/normalization, loudness-range gating and noise shaping remain outside this mastering stage. The separate mastering report carries the interpolated true-peak estimate. TPDF dither remains a final integer-PCM quantization step and is never applied to Float32 export.
