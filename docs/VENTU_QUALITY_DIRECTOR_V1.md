# Ventu Quality Director v1

**Scope:** deterministic, local-first generation guidance and offline signal-quality review.  
**Owners:** Reaper owns the policy and recommendation contracts; VentuSample owns audio DSP and VAS execution; Pytyliki owns reusable native ABI and processor-resource evidence; OPLAG owns static cloud planning only.

## Delivered vertical slice

- examples/audio-scripts/east-coast-heavyweight.vas is an executable VAS v1 chain using existing native catalogue entries: Quantum pion-punch, Audio Suite tape-saturator-pro, Live Humanizer microswing, and Quantum coherence-meter.
- Reaper integrations/ventu_audio_quality.rpr accepts a bounded measurement profile, blends reliable reference tempo/swing/density/stereo-width measurements into a generation base, and emits spectral/spatial/timing hints.
- The same Reaper module evaluates export evidence and returns READY, REVIEW, or REJECT plus independent risk flags for sample clipping, true peak, integrated loudness, stereo phase correlation, and DC offset.
- Reaper's neural-worker admission contract is deny-by-default: no remote provider, missing model assets, network, raw-audio upload, or audio-callback inference.
- Pytyliki's KREMNIY ABI fixture defines a fixed, 8-byte-aligned metadata header for a preallocated audio block descriptor. It is an ABI/layout contract, not a sample-processing backend or a claim of a complete Pytyliki compiler.
- OPLAG v2's companion plan models optional private metadata-only recommendation capacity. It is static and data-only; no provider API, cloud provisioning, remote execution, network access, secrets, or audio upload is performed.

## Reference-profile layout

Reaper's reference_profile_valid(profile) expects ten values in this exact order:

| Index | Field | Range |
|---:|---|---:|
| 0 | Estimated BPM | 20–400 |
| 1 | BPM confidence | 0–1 |
| 2 | Estimated swing percent | 0–100 |
| 3 | Swing detected | Boolean |
| 4 | Transients per second | 0–100 |
| 5 | Recommended density percent | 1–100 |
| 6 | Low-band share | 0–100 |
| 7 | Mid-band share | 0–100 |
| 8 | High-band share | 0–100 |
| 9 | Stereo width percent | 0–200 |

The three band shares must add to 90–110 percent. This is a sanity check for the normalized profile, not a claim that the spectrum itself is measured by Reaper. Values originate from VentuSample's offline MusicReferenceProfile analysis.

generation_guidance(profile, base, influence) expects a four-value base: BPM, swing percent, density percent, and stereo width percent. Its result is:

[status, bpm, swing, density, width, low_hint, high_hint, stereo_hint, timing_hint, rule_version]

Tempo changes only when confidence is at least 0.60. Swing changes only when confidence is at least 0.60 and swing was detected. Density changes only when confidence is at least 0.45. All changes are blended by the caller's 0–100 influence value and clamped to their documented bounds.

## Export evidence layout

export_quality_decision(report, target_lufs, ceiling_dbtp) expects:

[sample_peak_dbfs, true_peak_dbtp, integrated_lufs, stereo_correlation, dc_offset_linear, clipped_sample_fraction]

The values come from VentuSample's render/mastering and analysis reports. The output is:

[status, clipped, peak_risk, loudness_risk, phase_risk, dc_risk, target_lufs, ceiling_dbtp]

- REJECT: sample clipping or positive digital/true peak, or a nonzero clipped-sample fraction.
- REVIEW: true peak above the requested ceiling, integrated loudness more than 1.5 LU from the selected target, stereo correlation below -0.25, or DC offset above 0.001.
- READY: none of those measured risks were detected.

-9.5 LUFS and -1.0 dBTP are example targets for a deliberately loud hip-hop master, not universal delivery standards. Choose targets for the release medium, reference, dynamics, and client requirements. A READY result is only as good as the supplied measurements; it is not a subjective listening verdict.

## Applying the VAS chain and exporting

1. Open the VAS script with VentuSample's offline workstation compiler.
2. Review each module and its native controls; audition a copy of the source, not the original.
3. Use the existing offline mastering path with DC removal/high-pass only when the source measurement supports it. The true-peak limiter offers 2x, 4x, or 8x oversampling and a configurable ceiling.
4. Inspect integrated loudness and stereo-phase reports after the final render.
5. Pass those measurements to the Reaper quality director. Resolve every REVIEW or REJECT flag before publishing.

The VAS chain does not claim a live real-time plugin chain. The existing VST3 host remains an optional SDK-gated component; the VAS path is deterministic offline rendering.

## AI boundary and next milestone

The quality director is deterministic measurement-based assistance, not a trained neural model. No model weights were found in the current VentuSample project contract. The Reaper policy admits a local model only when the caller can prove local assets are installed and the execution is offline, outside the audio callback, and does not export raw audio. Until a versioned local model package, reproducible benchmark corpus, quality metrics, and deterministic inference adapter exist, no neural-generation feature is claimed.

This change does not close all DAW gaps. The broader v1 desktop work still needs independent implementation and verification for automatic plugin-delay compensation, plugin-state persistence, full MIDI instrument/recording, VST3 editor embedding, and the remaining waveform/clip editing workflows. Existing C++20/C11 DSP and host code are intentionally preserved; migration to Pytyliki is gated on signal, numerical, latency, performance, and output parity.
