# Architecture and audio contract

## Engineering entry points

- [Engineering governance](ENGINEERING_GOVERNANCE_V1.md)
- [Architecture Decision Records](adr/README.md)
- [Mathematical traceability](../math/README.md)
- [Architectural restructuring program](ARCHITECTURAL_RESTRUCTURING_PROGRAM_V1.md)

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
| Qt desktop | controls, folders, results/log, preferences |
| Parameters | typed settings, validation, seed, limits |
| Renderer | pattern scheduler, synthesis, stereo float buffers |
| Asset I/O | PCM16 import, 4-slice chop, pitch resample, WAV export |
| Master | sampler color, linked stereo compression, sample-peak ceiling and opt-in linked lookahead true-peak mastering |
| Manifest | generator settings, stochastic plan, key/mode, peak/RMS/crest, gated integrated LUFS and optional mastering report |
| Plugin host | 19 versioned built-in plugins, enable/disable lifecycle, bounded handlers and public registration API |
| Tests | Validation, repeatability, variations, WAV round-trip, stochastic DSP, schemas, plugin lifecycle and Quantum DSP checks |

The stochastic router, audio evidence contract, optional Reaper adapter, occasion planner, atomic-quantum module, careguard and audio telemetry have independently linkable targets with directly-owned tests. The Reaper bridge is isolated from the offline generator core and is disabled unless its source tree is explicitly supplied. The genre contract remains in `ventusample_core` because its current implementation calls parameter validation and enum-formatting functions still owned by `generator.cpp`; splitting it further requires extracting that shared parameter contract first. See [Source Decomposition v1](SOURCE_DECOMPOSITION_V1.md). The broader core is not yet fully decomposed: generator, genre validation, preset storage, audio diagnostics, plugin lifecycle, quantum-audio chain, mastering and UI integration remain aggregated until their shared value contracts are separated. No real-time engine or Qt dependency is implied.

## CRATE hip-hop production route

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

CRATE starter presets are stored in `examples/hip-hop-presets/` and use the existing `ventusample.preset.v1` loader. The desktop preset test loads each starter file through the native parser. The suite does not claim automatic BPM/key/transient detection, live recording, VST/AU hosting, LUFS targeting or EBU R128 programme compliance, or a multitrack song-arrangement timeline.

## Stochastic routing

The Audio Suite uses an independent AudioSuiteBuffer contract (stereo float, 8–384 kHz, at most 20 million frames) and a versioned 66-effect catalogue. Parameters are normalized to 0..1 and validated before execution. An effect chain is rendered on a working copy and only committed to the caller buffer when every effect succeeds. WAV import accepts PCM16 mono/stereo up to 128 MiB; mono is expanded to dual-mono. Export writes a new stereo PCM16 RIFF/WAVE file. CINEFORGE separately writes stereo PCM24 or IEEE Float32 RIFF/WAVE at 48/96 kHz.

The current implementation is offline and scalar. The DSP kernels are deterministic effect models and do not require a GPU, external library, audio device, or network access. Live audio callbacks, VST3/AU hosting, neural inference and full physical room reconstruction remain out of scope.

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

| Asset | Key metadata |
|---|---|
| Full Loop / Melody / Bass | selected root + scale |
| Drums | none |
| One-Shot Kit | pitched bass/pluck only |

v2 records `musical_key`, `mode_family` and `scale`; v1 remains supported. Labels describe generation settings, not auto-analysis of imported audio. Existing output files are not overwritten.

Golden Era profile: fixed source-slice order 0–2–1–3; kick/snare-weighted voicing and restrained hats. User BPM, swing and snare offset remain authoritative.

Rendering is offline on a worker thread. No real-time callback or audio-device access is provided.


## Independent budget-planning module

The bounded UAH budget planner is isolated in `modules/budget-planner/` and
built as `ventusample_budget_planner` (C++20). Its public contract is
`<ventusample/budget_planner.hpp>`. The module uses only the C++ standard
library and has no dependency on the audio renderer, DSP, plugins, Qt or the
Reaper bridge. The `ventusample_core` aggregate keeps a public compatibility
link; the focused budget test links directly to the standalone target. The
former source-tree header remains a compatibility shim for existing includes.
