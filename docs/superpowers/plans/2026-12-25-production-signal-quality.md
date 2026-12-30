# VentuSample Production Signal Quality Implementation Plan

> **For agentic workers:** Execute each task in order; tests are the acceptance gate.

**Goal:** Improve source-sample pitch/chop fidelity and provide loudness-aware, true-peak-bounded WAV export without breaking deterministic renders or existing presets.

**Architecture:** Add a prepared windowed-sinc sampler to the native C++20 core and use it in the generator's source-slice path. Add an opt-in EBU integrated-loudness export gain plan whose gain is bounded by an interpolated true-peak ceiling. Preserve old linear C compatibility API and PCM16 defaults.

**Tech Stack:** C++20, existing C11 compatibility DSP library, CMake, CTest.

**Spec:** User request dated 2026-12-25; existing contracts in `docs/MIDI_AND_RESAMPLING.md`, `docs/MASTERING.md`, `docs/LIVING_AUDIO_ENHANCER.md`, and `CONTRIBUTING.md`.

## Global Constraints

- Rendering remains deterministic for fixed seed, variation, source and parameters.
- The real-time/block DSP path must not acquire filesystem access, locks or per-block allocations.
- The new offline sampler prepares its coefficient table before the sample loop.
- Imported source slices must not leak samples from adjacent chops across slice boundaries.
- Existing linear C API remains available as a preview/compatibility function.
- PCM16 remains the default WAV format; existing normalization options keep their behavior.
- LUFS targeting is opt-in and must never exceed the selected true-peak estimate ceiling.
- No neural inference, device driver, physical-quantum DSP or external runtime dependency is claimed.

## Review Focus

- Extreme valid sample-rate and pitch ratios: verify bounded coefficients and finite output.
- Slice boundaries: verify adjacent slices cannot bleed through the sinc window.
- Transient-rich sources: verify downsampling suppresses folded ultrasonic energy.
- Short or silent exports: skip loudness targeting safely when integrated loudness is unavailable.
- True-peak-limited targets: never sacrifice the ceiling merely to hit requested LUFS.

---

### Task 1: Production windowed-sinc sample resampling

**Files:**
- Create: `src/production_resampler.hpp`, `src/production_resampler.cpp`
- Modify: `src/generator.cpp`, `CMakeLists.txt`
- Test: `tests/test_production_resampler.cpp`

**Interfaces:**
- `ProductionResampler::prepare(double sourceStepRatio) noexcept -> bool`
- `ProductionResampler::sample(const AudioBuffer&, size_t sliceStart, size_t sliceFrames, double sourcePosition, size_t channel) const noexcept -> double`

**Acceptance:** Adaptive odd-length Blackman-windowed sinc (minimum 33 taps, tap count scaled to the source/output ratio, maximum source step 24), 1024 fractional phases, cutoff scaled for downsampling, bounded per-slice reads, exact integer-rate bypass, deterministic output; use this sampler for every source chop.

### Task 2: Loudness-aware WAV normalization

**Files:**
- Modify: `src/generator.hpp`, `src/generator.cpp`
- Test: `tests/test_generator.cpp`

**Acceptance:** Opt-in integrated-LUFS target gain is limited by an interpolated true-peak ceiling; distinguish applied, ceiling-limited and unavailable/skipped analysis in export metadata. Reject conflicting normalization modes and invalid settings. Preserve existing PCM16/24/Float32 behavior.

### Task 3: Evidence and integration contracts

**Files:**
- Modify: `docs/MIDI_AND_RESAMPLING.md`, `docs/MASTERING.md`, `docs/ARCHITECTURE.md`
- Create: `docs/ECOSYSTEM_AUDIO_INTEGRATION.md`

**Acceptance:** Document numeric bounds and what is actually implemented. Map Reaper, Pytyliki, Kaskad, SAM and Duck capabilities to VentuSample without duplicating domain ownership or overstating unavailable model/driver functionality.

## Verification

- Run focused production-resampler and generator/export CTests.
- Run the complete portable CTest suite.
- Confirm deterministic render repeatability and existing PCM16 compatibility.
- Record GitHub Actions results for the exact feature-branch commit.
- Do not describe a signal as perceptually superior without listening evidence; automated tests establish numeric behavior, not subjective approval.
