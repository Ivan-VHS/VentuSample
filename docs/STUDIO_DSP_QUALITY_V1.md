# Studio DSP quality and WAV formats v1

**Status:** implemented in the native C++20 offline render path  
**Scope:** band-limited oscillator and source resampling, note-edge behavior and primary WAV import/export  
**Compatibility:** the C++ API retains PCM16 by default; the desktop generator defaults to Float32 for render preservation and offers PCM24 as the recommended integer delivery format

## What changed

### Band-limited oscillator

`PolyBlepOscillator` provides stateful sine, saw and pulse waveforms with PolyBLEP edge correction. Phase advances by frequency/sample-rate and wraps once per cycle. Frequencies outside the configured safe band and non-finite values are rejected with a silent sample; pulse width is bounded.

VentuSample uses a restrained PolyBLEP component in the Organ and Brass tone colors. Their existing additive character remains in place, while partials at or above 0.48 × sample rate are omitted rather than folded back into the audible band. This is a focused improvement to the existing generator, not a new synth host or a claim that every source in the engine is fully band-limited.

### Source-chop resampling

Source chops now use a deterministic, stereo-linked windowed-sinc interpolator instead of linear interpolation. Its Blackman window widens with the source-to-output rate ratio and applies a low-pass cutoff before decimation. This materially reduces aliasing when a 48/96/192 kHz source or a positive pitch shift is rendered to a lower output rate. Edge weights are normalized to avoid level droop at slice boundaries, and the existing short attack/release ramps remain in place. The fixed source chop order, seed streams and event schedule are unchanged.

The resampler is an offline operation; its work scales with the downsampling ratio. It does not perform time-stretch, automatic BPM detection or phase-vocoder processing.

### Note release

Generated tonal and bass voices receive a short smooth release at the end of their available voice window. This avoids ending a bounded buffer on an arbitrary non-zero sample. The release is deterministic and uses no random state.

### WAV input

The primary C++20 loader accepts:
- integer PCM16;
- integer PCM24;
- IEEE Float32;
- mono or stereo;
- sample rates from 8 kHz to 192 kHz.

The parser validates physical file size and declared RIFF extent before consuming chunks. It rejects malformed chunk sizes, duplicate format/data chunks, invalid block alignment, mismatched byte rate and non-finite Float32 payloads. Existing source-file and frame limits remain in force.

### WAV output

The primary C++20 `writeWave` API supports:
- PCM16 — existing API default and manifest v2 format, retained for existing callers;
- PCM24 — signed 24-bit little-endian integer PCM with optional deterministic TPDF dither;
- Float32 — IEEE 754 little-endian float with a frame-count fact chunk, preserving the internal float render for downstream mastering;

The desktop generator offers all three formats and defaults to Float32 for maximum render preservation. PCM24 is the recommended integer delivery format. PCM16 packs remain manifest v2; PCM24 and Float32 packs use manifest v3 with the physical encoding declared at the pack root.

Example:

~~~cpp
ventu::WavExportOptions options;
options.sampleFormat = ventu::WavSampleFormat::Pcm24;
options.tpdfDither = true;
options.ditherSeed = 0x2468ACE0u;

ventu::WavExportMetadata metadata;
std::string error;
if (!ventu::writeWave("loop-24bit.wav", audio, error, options, &metadata)) {
    // Keep the error visible to the caller; do not silently publish the file.
}
~~~

For Float32, set `sampleFormat = WavSampleFormat::Float32`; TPDF dither is not applicable and is rejected.

The `normalizeTruePeak` option requires `normalizePeak` and uses VentuSample's existing 4× windowed-sinc inter-sample peak estimate. This is a useful export estimate, not an ITU-R BS.1770 compliance certificate or an infinitely accurate true-peak measurement.

Integer PCM conversion clamps to the legal integer range. Float32 output intentionally does not clamp to [-1, +1], so it can preserve internal headroom. TPDF dither is deterministic and available for both PCM16 and PCM24; it is rejected for Float32. Non-finite samples are rejected before writing. Existing callers that do not select a new sample format continue to export PCM16.

## Existing mastering remains authoritative

The project already has an opt-in offline mastering pass with DC removal, high-pass filtering, a stereo-linked lookahead limiter and interpolated peak recheck. This work does not duplicate that chain or add the approximate C# high-pass / limiter implementation from the imported note. See [Offline mastering](MASTERING.md) for controls, bounds and measurement limits.

## Verification

The `ventusample-dsp-quality-v1` CTest target checks:
- PolyBLEP alias reduction against a naive saw at a known folded harmonic;
- finite/bounded oscillator output and deterministic phase reset;
- PCM24 WAV header, round-trip accuracy, seeded dither repeatability and manifest v3 agreement;
- PCM16/v2 and Float32/v3 generator pack exports with schema-to-WAV encoding checks;
- source resampling passband preservation, high-frequency alias rejection and seeded repeatability;
- Float32 WAV header, exact round-trip and preservation of samples above full scale;
- rejection of data outside the RIFF-declared container.

These are acceptance checks for the implementation. A successful export alone is not proof of subjective sound quality; listening review and named golden-audio fixtures remain separate quality work.
