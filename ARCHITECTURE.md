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

These are domain modules under one audio engine, not separate applications. The Playback Deck is a desktop presentation adapter over local file playback; it is not a competing audio engine.

## Offline rendering and desktop playback

### Offline lane — deterministic authority

Offline rendering is the reference path for reproducibility. A render is determined by the project graph, source fingerprints, seed, plugin versions and render settings. A change to any of these inputs changes the receipt. Golden fixtures and tolerance-aware tests distinguish exact integer/fixed-point processing from floating-point DSP where platform variance is expected.

### Playback Deck — local preview lane

The Qt desktop's Playback Deck uses QMediaPlayer and QAudioOutput to play user-selected local audio files through the system audio backend. It provides a bounded queue, transport, seeking, volume, output selection, speed, shuffle/repeat and local M3U playlists. It can show a min/max waveform envelope for PCM16 WAV files using the existing bounded C11 WAV reader.

Playback is a separate file-preview surface. It does not route audio through the offline renderer, claim a low-latency DSP callback, record microphone/line input, provide a multitrack arrangement, host VST/AU plugins, load drivers or fetch remote media. Codec availability follows the installed Qt Multimedia platform backend.

### Future DSP callback boundary

A future in-process real-time DSP callback, if implemented as a separate decision, must not allocate memory, block on locks, perform filesystem or network I/O, or wait on UI work. Control changes would cross a bounded queue and apply at safe block boundaries. The existence of the Playback Deck does not satisfy or imply this callback contract.

## Ownership boundaries

- **VentuSample owns all audio/DSP modules** across the ecosystem. DSP, sample generators, music-style models, mastering, audio diagnostics and audio audition UX belong here rather than in Pytyliki, Reaper or OPlague.
- **Reaper** may provide a scripting/expression interface and compile automation; it does not own audio buffers or the audio callback.
- **Pytyliki** may provide a validated processor profile for selecting safe render strategies. A benchmark score never changes audio output semantics automatically.
- The host OS and Qt Multimedia provide the system audio-output adapter; VentuSample does not install, configure or implement audio drivers.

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
