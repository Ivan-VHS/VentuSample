# Architecture and audio contract

**Baseline:** C++20 scalar offline renderer · Qt 6 Widgets · PCM16 WAV · manifest v2.

## Build-level module ownership

| CMake target | Responsibility | Dependency rule |
|---|---|---|
| `ventusample_pytyliki_dsp` | C11 compatibility DSP kernels | Independent low-level offline primitives |
| `ventusample_stochastic_router` | Seeded stochastic plans and offline buffer routing | Uses shared `AudioBuffer`/parameter value types; no generator implementation dependency |
| `ventusample_audio_evidence` | Validated signal evidence and canonical JSON | Independent contract library; transitively linked by core for compatibility |
| `ventusample_reaper_bridge` | Optional Reaper expression and selfhood ABI adapter | Links `reaper_ffi` only when `REAPER_SOURCE_DIR` is explicitly supplied |
| `ventusample_occasion_planner` | Pure bounded allocation and arrangement planning | No generator implementation dependency |
| `ventusample_atomic_quantum` | Bounded state-vector operations | Independent numerical module; no audio buffer dependency |
| `ventusample_careguard` | Pure guard/policy decisions | No Qt or generator dependency |
| `ventusample_audio_telemetry` | Atomic render/callback telemetry | Independent of renderer internals |
| `ventusample_core` | Genre-envelope validation, generator, plugin host, quantum audio, mastering, transactions, preset storage and audio diagnostics | Aggregates the remaining generator-dependent subsystems and independently built libraries; does not link Reaper |
| `VentuSample` | Optional Qt desktop and dialogs | Depends on core and the optional Reaper bridge; Qt does not enter DSP libraries |

## Functional layers

| Layer | Responsibility |
|---|---|
| Parameters | Typed settings, validation, seed and limits |
| Renderer | Pattern scheduler, synthesis, scheduled event frames, stereo float buffers |
| Stochastic Router | Weighted DSP pool, deterministic topology and trigger planning, offline segment processing |
| Quantum Audio Engine | 133 typed DSP module identities, 21 reusable processing kernels, ordered offline chain and WAV I/O |
| Asset I/O | PCM16 import, 4-slice chop, pitch resample, WAV export |
| Master | Sampler color, linked stereo compression, sample-peak ceiling |
| Sound Truth Duties v1 | Twenty named C11 offline-audio duties: validation, measurement, transactional ordered processing, sinc resampling, stereo handling, vocal cleanup, WAV I/O and final sample-peak gate |
| Manifest | Generator settings, stochastic plan metadata, key/mode, peak/RMS/crest |
| Plugin host | 19 versioned built-in plugins, enable/disable lifecycle, bounded handlers and public registration API |
| Tests | Validation, repeatability, variations, WAV round-trip, stochastic DSP, schemas, plugin lifecycle and Quantum DSP checks |

The stochastic router, audio evidence contract, optional Reaper adapter, occasion planner, atomic-quantum module, careguard and audio telemetry have independently linkable targets with directly-owned tests. The Reaper bridge is isolated from the offline generator core and is disabled unless its source tree is explicitly supplied. The genre contract remains in `ventusample_core` because its current implementation calls parameter validation and enum-formatting functions still owned by `generator.cpp`; splitting it further requires extracting that shared parameter contract first. See [Source Decomposition v1](SOURCE_DECOMPOSITION_V1.md). The broader core is not yet fully decomposed: generator, genre validation, preset storage, audio diagnostics, plugin lifecycle, quantum-audio chain, mastering and UI integration remain aggregated until their shared value contracts are separated. No real-time engine or Qt dependency is implied.

## CRATE hip-hop production route

CRATE (Crate, Rhythm, Arrangement, Texture, Export) maps the existing audio core to a hip-hop beatmaking session. It is a workflow and preset layer, not a new real-time engine.



CRATE (Crate, Rhythm, Arrangement, Texture, Export) maps the existing audio core to a hip-hop beatmaking session. It is a workflow and preset layer, not a new real-time engine.

| Studio room | Existing VentuSample path |
|---|---|
| Crate Scout | Bounded PCM16 WAV import and versioned pack metadata |
| Chop Bench | Four-slice placement and semitone resampling |
| Pocket Engine | BPM, swing, snare offset, triplet rolls and micro-humanization |
| Drum Room | Seeded drum generation and weighted drum voicing |
| Loop Lab | Full Loop, Melody, Drums, Bass and One-Shot Kit generation |
| Arrangement Grid | Bar-based phrases and seeded variations; no full song timeline is implied |
| Texture Rack | 133 typed DSP module identities over 21 reusable kernels |
| Beat Router | Eight-effect deterministic offline routing |
| Mix Booth | Filters, saturation, linked bus compression and peak/RMS/crest checks |
| Pressing Plant | PCM16 WAV output and pack manifests v1/v2 |

CRATE starter presets are stored in `examples/hip-hop-presets/` and use the existing `ventusample.preset.v1` loader. The desktop preset test loads each starter file through the native parser. The suite does not claim automatic BPM/key/transient detection, live recording, VST/AU hosting, LUFS certification or a multitrack song-arrangement timeline.

## Stochastic routing

The offline router mutates a rendered stereo buffer before WAV encoding. It draws weighted effect entries from the configured pool without replacement and creates serial, parallel or hybrid routes. Its eight built-in processors are low-pass, high-pass, saturator, bitcrusher, delay, reverb, ring modulation and stereo width.

| Control | Contract |
|---|---|
| Pool | 8 individually switchable effects; default weights are defined in `defaultStochasticPool()` |
| Topology | Hybrid, serial or parallel; 2–4 bounded branches |
| Triggers | Per file, per bar, or renderer-scheduled onset/event frames |
| Intensity | 0–100%; zero-intensity path is transparent |
| Wet / feedback | maximum 65% / 72% |
| Crossfade | 5–20 ms at mutation boundaries |
| RMS gain | bounded compensation, 0.5–2× |
| Peak guard | sample peak ceiling no higher than −0.3 dBFS |
| Seed | generator seed + variation + trigger index |

Onset mode uses event frames generated by the procedural renderer. It does not perform transient detection on arbitrary imported WAV material. Triggered routes are offline, not real-time plugin hot-swaps.

## Quantum Audio Engine

The separate audio lab exposes 133 typed module identities in five families, built from 21 reusable DSP kernels. It uses a local offline WAV pipeline, ordered chains and per-module controls. It is not a realtime DAW host or physical quantum-computing system; module catalogue details are documented in `QUANTUM_AUDIO_ENGINE.md`.

## Numeric limits

| Parameter | Range |
|---|---|
| BPM / bars / variations | 60–190 / 1–16 / 1–32 |
| Swing | 50–68% |
| Density / grit / saturation / stereo | 0–100% |
| High-pass / low-pass | 20–300 Hz / 2–20 kHz |
| Snare offset | −30…+30 ms |
| Bus compressor | 1:1–12:1 |
| Sample rate | 22050 / 44100 / 48000 / 96000 Hz |
| Source WAV | PCM16 mono/stereo, 8–192 kHz |
| Source bounds | 128 MiB / 20,000,000 frames |
| Pitch / mix | −12…+12 semitones / 0–100% |

Low-pass must exceed high-pass and stay below 0.49× sample rate. Source transposition uses resampling, not time-stretch.

## Manifest and tonality

Manifest v2 records stochastic enablement, seed, intensity, trigger, pool mask and topology; each file entry stores the route names actually selected for that output. These are optional schema fields so existing v2 manifests remain valid. v1 remains supported.

| Asset | Key metadata |
|---|---|
| Full Loop / Melody / Bass | selected root + scale |
| Drums | none |
| One-Shot Kit | pitched bass/pluck only |

Key labels describe generation settings, not auto-analysis of imported audio. Existing output files are not overwritten. Golden Era profile: fixed source-slice order 0–2–1–3; kick/snare-weighted voicing and restrained hats. User BPM, swing and snare offset remain authoritative.

Rendering is offline on a worker thread. No real-time callback or audio-device access is provided.
