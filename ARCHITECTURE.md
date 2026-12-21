# VentuSample — CrateGraph Audio Architecture

## Product identity

**VentuSample is the dedicated audio-production and deterministic sample-generation environment.** It owns sound: source ingestion, chopping, synthesis, DSP, musical time, arrangement, effects, loudness analysis and export.

The new organizing idea is **CrateGraph**: a production session is an explicit graph of source material, transformations, musical events and rendered assets.

`Source → Chop → Pocket → Sound Design → Arrangement → Mix → Print`

## Domain vocabulary

| Canonical name | Responsibility |
|---|---|
| **Crate** | A self-contained project with sources, metadata, presets, seed and history. |
| **Chop Desk** | Non-destructive slicing, transient markers, pitch and playback mapping. |
| **Pocket Engine** | Musical time, groove, swing, rhythmic placement and pattern variation. |
| **Tone Lab** | Synthesis, sampler voices, filters, saturation and modulation. |
| **Route Graph** | Explicit effect and bus routing with cycle and latency checks. |
| **Print Engine** | Deterministic offline rendering and export. |
| **Meter Room** | Peak, RMS, loudness, crest and phase diagnostics. |
| **Session Receipt** | Seed, versions, parameters, source fingerprints and output hashes. |

These are domain modules under one audio engine, not separate applications.

## Procedural synthesis core

The reusable offline synthesis primitives live in `src/procedural_synthesis.*` and are linked into `ventusample_core`:

- `AudioFormat` and non-owning interleaved `AudioBlock` validate bounded sample dimensions; block gain and clear operations work in caller-owned memory.
- `PolyBlepOscillator` provides sine, PolyBLEP saw/square, triangle and seeded white-noise waveforms.
- `AdsrEnvelope` uses explicit sample-counted Attack, Decay, Sustain and Release transitions.
- `renderKick` writes a seeded mono kick into caller-owned memory, with parameter checks and a ten-second render bound.

These operations do not allocate during sample/block processing. Buffer ownership and file output remain in the offline render/orchestration layer. This module is not a live device callback, VST/AU host or driver.

## Two execution lanes

### Offline lane — deterministic authority

Offline rendering is the reference path for reproducibility. A render is determined by the project graph, source fingerprints, seed, plugin versions and render settings. A change to any of these inputs changes the receipt. Golden fixtures and tolerance-aware tests distinguish exact integer/fixed-point processing from floating-point DSP where platform variance is expected.

### Realtime lane — bounded preview

The audio callback is a hard real-time boundary. It must not allocate memory, block on locks, perform filesystem or network I/O, or wait on UI work. Control changes cross a bounded lock-free queue and are applied at safe block boundaries. Preview may use approximations, but the UI must distinguish preview from final print.

## Ownership boundaries

- **VentuSample owns all audio/DSP modules** across the ecosystem. DSP, sample generators, music-style models, mastering and audio diagnostics belong here rather than in Pytyliki, Reaper, OPlague or Duck.
- **Reaper** may provide a scripting/expression interface and compile automation; it does not own audio buffers or the audio callback.
- **Pytyliki** may provide a validated processor profile for selecting safe render strategies. A benchmark score never changes audio output semantics automatically.
- **Duck** may provide platform audio services and device ABI, but VentuSample keeps a portable engine and host adapters.

## Data and interface contracts

A project file is versioned and migratable. Source media is referenced by stable identity plus content hash; transformations are non-destructive nodes. Every generator exposes bounded parameters and an explicit seed policy. Plugin interfaces declare version, channel layout, latency, precision and realtime-safety level. Unsupported or unsafe plugins are excluded from the realtime lane.

## First vertical slice

1. Make Crate the canonical owner of sources, seed, graph and render settings.
2. Connect one chop-to-pocket-to-print path through the shared Print Engine.
3. Produce a Session Receipt and reproduce the same output in CI.
4. Verify callback allocation/lock constraints and queue-overflow behavior.
5. Add graph validation for cycles, channel layouts and latency accounting.
6. Consolidate duplicate generator, stochastic routing and effect paths behind the canonical graph without dropping working features prematurely.

## Invariants

- The same Crate inputs produce the same offline render within the declared numeric tolerance.
- Realtime callbacks are bounded and non-blocking.
- Source media is never destructively rewritten by ordinary editing.
- Musical time supports tempo and meter maps; a project is not forced into one BPM.
- Only VentuSample is the audio/DSP owner in this ecosystem.
