# Adaptive generation and signal quality v1

**Primary owner:** VentuSample  
**Policy owner:** Reaper  
**Native measurement support:** Pytyliki  
**Status:** additive source examples and cross-repository contracts; no neural model, real-time VST3 instrument host or completed full-DAW parity is claimed.

## What the working Ventu path already provides

VentuSample has a deterministic procedural generator, independent seeded random domains, style/genre contracts, source slicing, procedural instruments, the Quantum Audio / Audio Suite / Live Humanizer catalogues, Sound Completion, Living Audio Enhancer, stochastic routing, sample and spectrum diagnostics, LUFS analysis, stereo-phase analysis, offline mastering and WAV export. The unified .vas runtime composes the three built-in engines transactionally. Its documented catalogue contains 133 Quantum, 66 Audio Suite and 133 Live Humanizer modules.

The standalone DAW engine provides tracks, clips, takes, comp regions, sends, automation, inserts, transport, recording, meters and deterministic offline bounce. VST3 audio-effect hosting is optional and requires an already installed Steinberg SDK. It is not an instrument/MIDI host and does not yet provide automatic plug-in delay compensation, persistent VST3 state, multi-bus/sidechain support or vendor editor embedding.

## Added cross-engine recipe

The file examples/audio-scripts/utka-heavyweight-cross-engine.vas is an offline recipe built only from existing catalogue entries:

- Quantum quark-confiner for low-end center discipline;
- Quantum strange-quark for restrained harmonic body;
- Quantum pion-punch for transient contour;
- Audio Suite tape-saturator-pro for moderate tape color;
- Live Humanizer microswing for groove variation.

The parameters are conservative starting points, not a guaranteed mastering preset. Compare bypassed and processed renders at matched playback level. Keep the original buffer and export a new file. Follow the chain with Ventu's existing phase/loudness diagnostics and opt-in true-peak mastering.

## Reaper quality advisor and feedback loop

The matching Reaper source policy lives in Reaper/examples/audio/generation_quality_advisor.rpr. It consumes a versioned measurement receipt, validates a named target, returns ten quality flags and a deterministic readiness index, and evaluates explicit user feedback for the next seeded variation.

No analysis or generation is permitted in an audio callback. Remote inference, network fallback and credit-consuming generation remain denied by Ventu's existing generation_provider_policy. The current advisor is transparent rule-based decision support; it is **not** a trained neural network and cannot hear or judge music.

## Export discipline

- Use Float32 for intermediate render hand-off where headroom must be preserved.
- Use PCM24 with deterministic TPDF dither for a high-resolution integer delivery.
- Retain PCM16 where compatibility requires it.
- Apply the existing linked true-peak limiter only with an explicit mastering profile and measured ceiling.
- Treat the 4×/8× windowed-sinc peak value as a useful estimate, not a certification.
- Store output profile, seed, module order, measurements and hashes in the existing render/session receipt where supported.

Do not chase a higher peak or RMS number by clipping, flattening transients or widening anti-phase low frequencies. “Fat” means controlled low end, stable center, harmonic density, transient authority and translation—not simply a louder file.

## Explicit next DAW gates

The current DAW remains a bounded v1, not full parity with mature commercial DAWs. Remaining product gates include project save/load and recovery; undo/redo; waveform editing, snap/grid and trim/fade; MIDI playback/recording and instrument hosting; mixer send and automation editors; VST3 component/controller state and vendor editor; automatic PDC with latency-aligned parallel paths; sidechain/multi-bus support; high-quality sample-rate conversion; and automated cross-project golden-audio fixtures.

These need real engine/storage/UI/host code and differential audio tests. A Reaper policy file or .vas preset does not implement those missing product surfaces.
