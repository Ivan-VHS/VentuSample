# Sample Quality Gate

**Status:** native C++20 diagnostics plus an automatic bounded remediation path in the generator; CI evidence is tied to the release commit.  
**Owner:** VentuSample audio/DSP domain  
**Entry point:** `ventu::analyzeSampleQuality` in `src/sample_quality.hpp`

## Purpose

The Sample Quality Gate provides repeatable technical inspection of a sample, loop, stem or rendered WAV. It combines the existing Ventu analyzers instead of creating competing peak and loudness implementations. The analyzer itself remains read-only; the generator runs bounded corrections on its private render buffer, then remeasures the corrected result. User source files are not modified.

This is a technical signal-integrity gate, not an automatic judgment of musical taste, arrangement, originality, emotional impact or prompt adherence. It does not claim feature parity with Suno or any other generative music platform. That would require a separately defined perceptual benchmark, diverse reference corpus, listening tests and model-generation capabilities.

## Measurements

The report includes:

- Input validity, sample rate, channel count, frame count and duration.
- Sample peak, an 8× windowed-sinc true-peak estimate, RMS and crest factor.
- Per-channel DC-offset maximum and clipped-sample ratio.
- Opening 50 ms RMS relative to whole-file RMS as a transient/body indicator.
- Stereo correlation and a mono fold-down RMS ratio to expose cancellation risks.
- Integrated loudness when the signal is long enough and supported by the existing integrated-loudness analyzer (legacy BS.1770-5 basis; not claimed as BS.1770-6 certification).
- A bounded 4096-point maximum radix-2 FFT profile: spectral centroid, flatness and normalized energy in sub, low, mid, upper-mid and air bands.

The spectrum is descriptive, not a genre-neutral target curve. A low centroid may be correct for a sub or bass sample. Absence of integrated LUFS for a sub-400 ms one-shot is reported as informational, never as a fabricated number or an automatic failure.

## Score and diagnostics

The report exposes a 0–100 **technical score**, stable issue codes, severity, dimension, explanation and remediation guidance.

Grade mapping:

| Grade | Score |
|---|---:|
| Excellent | 92–100 |
| Strong | 82–91 |
| Usable | 70–81 |
| Needs work | 50–69 |
| Rejected | 0–49 |

The default gate requires a score of at least 75 and no Error-level issue. The profile makes thresholds explicit and overridable per material or delivery specification. Default checks cover digital silence, very low RMS, clipping, estimated true-peak headroom, DC offset, stereo phase cancellation, duration and an optional target-LUFS deviation.

The score is a deterministic engineering heuristic, not a trained perceptual-quality model. It must not be marketed as an objective measure of artistic quality. Thresholds should be calibrated against named fixtures and use-cases before being used as a release policy.

## Bounded repeatability rounds

`SampleQualityOptions.maxRounds` accepts a caller-supplied budget ceiling from **654** through **6,548,531,251**. It is not a request to burn that many identical complete scans. The analyzer compares repeated reports and exits as soon as the configured number of consecutive full reports agrees (default: three). At most eight full analysis passes are executed in one call; a safety-cap warning is emitted if the evidence does not converge. This prevents an enormous user-supplied ceiling from becoming a CPU-denial-of-service vector.

The repeated scans validate deterministic report convergence. The generator's delivery orchestrator uses the report to apply only bounded, measurable corrections to its private render buffer: per-channel DC removal, linked 8× true-peak limiting, and progressive stereo-side reduction when mono fold-down loses excessive energy. It re-runs the analyzer after each correction and records the exact actions and pass count in the pack manifest. The original imported source remains untouched.

## Desktop workflow

The same policy runs automatically on every native generator export before PCM quantization and manifest finalization. The desktop WAV diagnostic remains an optional read-only inspection tool; it is not a human approval step and cannot promote or block a pack by itself.

## Current limits

- No neural audio embedding, semantic similarity, genre recognition or musicality score.
- No claim of Suno-level generation or mastering; this gate only measures properties implemented in the local signal path.
- Automatic delivery correction is limited to DC removal, linked true-peak limiting and stereo-side reduction. Irrecoverable clipping, invalid frames and non-finite samples block the render; the pipeline never fabricates lost signal detail.
- No neural denoising, de-clicking or de-reverberation is claimed.
- True peak uses Ventu's 8× windowed-sinc estimator and limiter. This remains an internal measurement, not a claim of independent BS.1770-6 certification.
- Spectrum analysis uses a bounded mid-file window and is a diagnostic snapshot, not a full time-frequency or perceptual masking analysis.
- Build, test and UI validation must be tied to a specific revision and platform. An unrun check remains unverified.

## Verification

The dedicated C++ test executable is `ventusample_sample_quality_tests`; CTest name: `ventusample-sample-quality-gate`. Test coverage includes repeatability, non-mutating diagnostics, short one-shots, silence, clipping, anti-phase stereo, malformed frames, non-finite samples, round-budget limits and profile-specific loudness behavior. The export path separately verifies automatic corrections and release blocking.

Run the native test suite with:

```sh
cmake -S . -B build -DVENTU_BUILD_DESKTOP=OFF -DVENTU_BUILD_TESTS=ON
cmake --build build --parallel 2
ctest --test-dir build --output-on-failure
```
