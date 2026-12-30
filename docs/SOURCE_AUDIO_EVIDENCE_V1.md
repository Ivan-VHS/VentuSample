# Source Audio Evidence v1

**Owner:** VentuSample measures source samples; Reaper validates evidence and owns the reversible plan.  
**Execution:** offline, deterministic, read-only analysis.  
**Scope:** original WAVs with incomplete or absent generation provenance.

## Why this exists

A rendered source WAV may not contain a generator seed, tempo, key, renderer revision, or transient map. These fields describe the origin of the file; they cannot be reconstructed as facts from the file header. The new contract stores each field as `present`, `not_present`, or `unknown`. A missing or uninspected field carries `nothing`, never a placeholder number or guessed version.

The existing `ventu.audio-quality-snapshot.v1` remains appropriate for measured generation/finishing assistance when its required measurements and render identity are available. This source-evidence contract is separate so archived WAVs do not have to invent a seed or tempo merely to pass a validator.

## Windowed channel evidence

`ventu::evidence::analyzeChannelMapV1` is added to the existing `ventusample_audio_evidence` library. It accepts interleaved float PCM and measures consecutive frame windows. The default window is 100 ms; windows shorter than 1 ms are rejected. The result includes left/right, Mid/Side and overall RMS; Side energy share; channel correlation with a validity flag; per-window topology; and exact frame boundaries for topology transitions.

For stereo material, `mono-dominant` requires Side energy at or below 1% and valid channel correlation of at least 0.98. Low Side energy alone is not enough: phase-inverted or decorrelated content is not called mono. Silence is reported separately. Single-channel WAVs are reported as `mono-source`, not as a stereo-to-mono transition.

`canonicalChannelMapJsonV1` binds measured windows to the source SHA-256 and emits deterministic JSON with `measurement_state: measured`, `read_only: true`, and `musical_grid_inferred: false`. The source samples are not modified.

## Reaper contract

`ecosystem/ventusample/source_audio_evidence_v1.rpr` validates source identity and format, explicit metadata-presence states for seed/BPM/key/generator/transients, complete and contiguous frame windows, and consistency between Side energy/correlation and the mono-dominant label. It returns the first stereo-to-mono boundary as a measured frame and time in seconds.

The repair plan is deliberately not a DSP render. It requests an evidence sidecar and flags a mono-dominant boundary for listening review. It explicitly prohibits destructive chops, stereo widening, time stretch, beat-grid quantization, and fabrication of missing provenance.

## Integration boundary

- VentuSample's existing audio-evidence library measures the actual PCM buffer.
- The application adapter maps measured windows and source metadata states into the Reaper evidence tuple.
- Reaper validates the tuple and returns an auditable plan.
- Any later audible treatment must be a separate, user-approved, reversible offline render and must pass existing Ventu quality checks.

This patch does not change generator, mastering chain, DSP callback, project tempo, musical key, or source file. It does not claim to have analyzed any WAV that was not supplied to the analysis process.

## Verification

The C++ channel-map test covers a stereo-to-dual-mono transition at 1.0 s, mono-source, phase inversion, silence, non-finite samples, unsupported layouts, invalid window sizes, deterministic serialization, and source-buffer preservation. Reaper has matching reference-runtime and bytecode-VM tests for absent metadata, complete window coverage, mono classification, and no-invention rules.
