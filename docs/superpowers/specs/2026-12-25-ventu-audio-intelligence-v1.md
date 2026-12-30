# Ventu Audio Intelligence Assist v1

**Status:** implementation slice for review  
**Owner:** VentuSample audio domain; Reaper owns orchestration and admission policy  
**Execution:** deterministic, local-only, offline worker; no model runtime

## Goal

Turn measured audio evidence into bounded, reproducible generation and finishing guidance. The assist profile maps to VentuSample's existing `LivingAudioOptions`, the reviewed `.vas` offline chain and the existing mastering/export controls. Candidate renders are evaluated before a human A/B audition; no preset is silently promoted.

## Architecture

1. VentuSample measures the actual render and publishes a versioned `ventu.audio-quality-snapshot.v1` record.
2. Reaper validates the record and user intent, derives an assist profile, recommends a local VAS chain and constructs a PCM24/TPDF export profile.
3. VentuSample applies the approved settings using its existing DSP/render implementations.
4. Reaper compares the candidate snapshot with its baseline and permits local promotion only after the numeric safety gate and explicit human approval.

Reaper does not process audio samples. The existing VentuSample engines remain the sole owners of synthesis, buffers, DSP, mastering, plugin execution and export.

## Snapshot contract

The snapshot is a 19-item list, in this exact order:

| Index | Field | Type and bounds |
|---:|---|---|
| 0 | schema | `ventu.audio-quality-snapshot.v1` |
| 1 | version | integer `1` |
| 2 | sample rate | integer 8,000–192,000 Hz |
| 3 | channels | integer 1 or 2 |
| 4 | frames | integer 1–20,000,000 |
| 5 | sample peak | −144…+12 dBFS |
| 6 | estimated true peak | −144…+12 dBTP |
| 7 | RMS | −144…+6 dBFS |
| 8 | integrated loudness | −70…+6 LUFS |
| 9 | crest factor | 0…60 dB |
| 10 | DC offset | −144…0 dBFS |
| 11–13 | low/mid/high energy shares | each 0…100%; sum 99.5…100.5% |
| 14 | stereo side-energy share | 0…100% |
| 15 | stereo correlation | −1…1 |
| 16 | estimated tempo | 20…400 BPM |
| 17 | tempo confidence | 0…1 |
| 18 | deterministic seed | unsigned 32-bit integer |

A mono snapshot must report width 0% and correlation 1.0. Missing measurements are not replaced with zero; an incomplete snapshot is rejected.

## Generation intent and assist output

The intent is a five-item list: schema `ventu.generation-intent.v1`, then warmth, punch, width and clarity biases (integers 0–100).

The assist is a 14-item list:

`[schema, version, style, seed, enhancerEnabled, warmth, transientPunch, stereoWidth, deHarsh, outputCeiling, masterTrimDb, vasPreset, exportProfile, findings]`.

The initial style is `heavyweight-east-coast`. Values are bounded, derive only from the supplied measurements and intent, and repeat exactly for identical inputs. The preset is `examples/audio-scripts/heavyweight-punch.vas`. The export profile requests local PCM24, deterministic TPDF dither and −1.0 dBTP estimated ceiling.

Findings are eight booleans, in order: sample clipping, true-peak above −1 dBTP, low-band share below 22%, crest below 5 dB, stereo phase risk, high-band share above 40%, DC offset above −60 dBFS, weak tempo evidence (confidence below 0.35).

The four enhancer controls map to VentuSample's existing `LivingAudioOptions`: warmth, transientPunch, stereoWidth and deHarsh. `outputCeiling` is an amplitude value, not dBFS. The master trim is a separate recommendation for the existing mastering stage.

## Export admission

An export profile contains schema, version, sample rate, channel count, format (`pcm16`, `pcm24` or `float32`), true-peak ceiling (−12…−0.1 dBTP), TPDF flag and seed. Float32 with TPDF is invalid. Only local export is admitted and it always requires explicit user confirmation.

## Self-improvement gate

A candidate is comparable only when rate, channels, frame count and seed match the baseline. It must have no sample clipping, estimated true peak at or below −1 dBTP, DC offset at or below −60 dBFS, no severe stereo phase inversion, and no more than 0.25 dB regression in sample/true peak. The result is only `READY_FOR_A_B_REVIEW`; it is not an automatic quality verdict. Local profile promotion additionally requires explicit human approval after listening.

## Safety and truthful maturity

- This is a deterministic measurement-driven assistant, not a trained neural network or text-to-music model.
- No network access, paid API, hidden upload, model download, background capture or training is introduced.
- Analysis and DSP stay outside the real-time callback.
- Unknown metrics, untrusted plugin binaries and unsupported formats fail closed.
- VST3 binaries remain explicitly trusted in-process code; this slice does not claim to add plugin sandboxing, MIDI instruments, native editors, state persistence or full DAW feature parity.
- Numeric metrics cannot establish musical taste or subjective sound quality. Listening review remains mandatory.
