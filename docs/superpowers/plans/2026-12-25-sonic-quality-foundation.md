# VentuSample Sonic Quality Foundation — Implementation Plan

> **For agentic workers:** Implement the checked-in tasks in order and preserve the repository's audio-domain ownership.

**Goal:** Give VentuSample a production-grade deterministic offline sample-rate converter and make its existing Sound Truth processing contract part of the compiled and tested audio library.

**Architecture:** Keep audio DSP and sample mutation in VentuSample. Add a bounded windowed-sinc converter beside the legacy preview interpolator, then compile and test the already-authored Sound Truth ordered offline chain against it. Reaper remains the musical-policy and report-validation layer; Pytyliki contributes only generic native/ABI practices; DAK remains a device/transport adapter.

**Tech Stack:** C11, CMake, CTest, deterministic float32 audio buffers.

**Spec:** `docs/SOUND_TRUTH_DUTIES_V1.md`, `docs/MIDI_AND_RESAMPLING.md`, and `docs/VHS_DSP_FRAMEWORK_V1.md`.

## Global Constraints

- Preserve the existing `ventu_audio_resample_linear` API and its preview-quality behavior.
- Keep audio-specific processing, format conversion and sample mutation in VentuSample.
- Accept only bounded finite mono/stereo buffers at 8–192 kHz and never publish partial outputs.
- Retain deterministic fixed-order offline processing; do not claim a real-time or device-host guarantee.
- Keep existing PCM16 export defaults and backwards compatibility.

## Review Focus

- Downsampling must suppress content above the destination Nyquist frequency.
- In-band content must retain near-unity gain.
- Constant/DC input must remain constant at boundaries.
- Invalid/non-finite input must be rejected without changing caller-owned output.
- Sound Truth ordered processing must preserve its transactional behavior when SRC or a later stage fails.

---

### Task 1: Production sinc resampling and Sound Truth build integration

**Files:**
- Modify: `src/compat/pytyliki-dsp/resample.h`
- Modify: `src/compat/pytyliki-dsp/resample.c`
- Modify: `src/compat/pytyliki-dsp/sound_truth.c` (only if required by verification)
- Modify: `CMakeLists.txt`
- Modify: `tests/compat/test_resample.c`
- Enable: `tests/compat/test_sound_truth.c`

**Interfaces:**
- Produces: `int ventu_audio_resample_sinc(const pl_audio_buffer*, unsigned, pl_audio_buffer*)`.
- Reuses: existing `pl_audio_buffer`, `pl_sound_process_offline`, and Sound Truth profile/step types.

- [ ] Add pass-band, anti-alias, DC-preservation and transactional-failure tests and register the previously unbuilt Sound Truth implementation/test.
- [ ] Implement a deterministic windowed-sinc kernel with a fixed coefficient/phase table, anti-alias cutoff when reducing sample rate, bounded allocation and publish-on-success semantics.
- [ ] Keep the linear preview converter unchanged.
- [ ] Run the resampling and Sound Truth CTest targets, then the complete portable-release test preset.

### Task 2: Public contract and evidence

**Files:**
- Modify: `docs/MIDI_AND_RESAMPLING.md`
- Modify: `docs/SOUND_TRUTH_DUTIES_V1.md`
- Add tests only where the implementation exposes a new measurable guarantee.

- [ ] Document the production sinc path separately from linear preview conversion.
- [ ] Record exact limitations, bounds and test evidence; do not imply that the existing DAW transport already supports automatic cross-rate clip mixing.
