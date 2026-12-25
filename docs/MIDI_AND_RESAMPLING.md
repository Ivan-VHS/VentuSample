# MIDI parsing and offline sample-rate conversion

VentuSample provides two bounded C11 conversion paths. Choose the path according to the task rather than using a preview interpolator for a production export.

## Production windowed-sinc conversion

`resample.h` exposes `ventu_audio_resample_sinc` for offline export and quality-sensitive conversion:

- Interleaved mono/stereo float32 buffers, 8–192 kHz, at most 4,800,000 output frames.
- A deterministic 64-tap Blackman-windowed sinc kernel with 1,024 fractional phases.
- A 0.94 Nyquist transition factor on downsampling to suppress content that would fold above the destination Nyquist frequency.
- Per-phase coefficient normalization and endpoint extension, preserving constant/DC signals through the finite filter window.
- Float64 accumulation, finite-value checks, bounded allocation and publish-on-success output semantics.
- Same-rate conversion returns an exact sample copy.
- Return codes: 0 success, -1 invalid input/processing failure, -2 allocation failure.

The converter is offline. It does not claim a real-time callback budget, sample-accurate fractional latency compensation, or identical floating-point bits across different math-library implementations. The pass-band, alias-rejection, DC-edge and transactional-failure guarantees are covered by `ventusample-resample`.

## Preview linear conversion

`ventu_audio_resample_linear` remains available unchanged for low-cost preview workflows. It uses deterministic linear interpolation and does not apply an anti-alias filter. Do not use it for a final downsampled master when the sinc path is available.

## Standard MIDI File inspection

`midi_file.h` parses Standard MIDI File formats 0 and 1 from caller-supplied bytes. It reports note-on/note-off events, program changes, tempo events, time signatures, track count and ticks per quarter note.

The parser:
- accepts at most 32 MiB, 256 tracks and 1,000,000 extracted events;
- checks every chunk, variable-length quantity, event payload and tick accumulation;
- supports channel running status, tempo and time-signature metadata;
- rejects SMPTE time division, format 2 and malformed/truncated chunks;
- never opens a MIDI device, schedules playback or modifies an input file.

The parser is an importer, not a player or sequencer. The event buffer is supplied by the caller. If it is too small, parsing returns `-2` without publishing a partial event list or summary.

## Build and test

The sources are part of `ventusample_pytyliki_dsp`. CTest targets `ventusample-resample`, `ventusample-sound-truth-v1` and `ventusample-midi-file` cover conversion quality, ordered offline processing, boundaries, metadata, notes, capacity failures and malformed data.

```sh
cmake -S . -B build -DVENTU_BUILD_DESKTOP=OFF -DVENTU_BUILD_TESTS=ON
cmake --build build --parallel
ctest --test-dir build --output-on-failure
```
