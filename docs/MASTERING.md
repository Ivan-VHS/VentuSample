# Offline mastering and quality print

VentuSample's generated-pack workflow now uses a quality-first finishing profile by default. It remains a controlled offline print chain, not a replacement for a full mastering suite or a claim of loudness-standard certification. The generator UI exposes switches for mastering, Living Enhancement, True-Peak normalization and WAV bit depth.

## Pack signal path

For each generated variation, the deterministic pack path is:

1. Native renderer and optional seeded stochastic routing.
2. Optional Living Audio Enhancement: oversampled warmth/saturation, transient shaping, restrained de-harshing, M/S stereo-width treatment and a bounded lookahead output guard.
3. Linked-channel offline true-peak mastering: DC removal, optional high-pass, input trim, lookahead peak control and a final safety recheck.
4. Optional 8× windowed-sinc true-peak normalization to the selected target (−1 dBTP by default).
5. WAV encoding as PCM16, PCM24 or IEEE Float32. TPDF dither is available for integer PCM only and uses a deterministic per-file seed.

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
mastering.oversampling = 4;

const auto result = ventu::generatePack(parameters, outputFolder, nullptr, mastering);
~~~

The separate `writeWave(path, audio, error)` convenience API deliberately retains its legacy PCM16, no-normalization defaults. Explicit `WavExportOptions` can select PCM16/PCM24/Float32, sample-peak normalization or true-peak normalization, and deterministic TPDF dither for integer PCM. The shared `estimateTruePeak(audio, 8)` API returns a linear-amplitude estimate and rejects malformed buffers or unsupported oversampling factors with NaN.

## Processing bounds

| Control | Accepted values |
|---|---:|
| Input gain | −24…+24 dB |
| High-pass | 0 Hz (off) to less than 0.45 × sample rate |
| True-peak ceiling | −12…−0.1 dBTP |
| Lookahead | 0…20 ms |
| Release | 1…1000 ms |
| Mastering oversampling | 2×, 4× or 8× |
| Living enhancer oversampling | 2× or 4× |
| Input | 8–192 kHz, 1–8 channels, at most 20 million frames |

All processors reject non-finite input. Living enhancement is processed in bounded chunks and commits audio only after the offline pass succeeds. The linked limiter applies the same gain to every channel, so a stereo peak does not pull the image off-centre.

## Evidence and limits

The pack manifest records the output encoding, seed domains, gated integrated LUFS where the render is long enough, sample peak, RMS, crest, stereo measurements and mastering gain/true-peak evidence. The true-peak estimator is a documented windowed-sinc estimate; it is not represented as an ITU-R BS.1770 true-peak certification. Integrated LUFS is reported, not targeted, and the system does not claim EBU R128 programme compliance.

PCM quantization and dither occur after the floating-point processing chain. The reported true-peak target is calculated before final integer quantization; the final quantized file can differ by less than the quantizer step. The separate direct `writeWave()` API remains backward-compatible and defaults to PCM16.

## Explicitly not included

This profile does not implement LUFS targeting, loudness-range matching, reference mastering, multiband compression, dynamic EQ or a certification workflow. It does not replace producer listening, source-rights checks or monitoring on the intended playback system.
