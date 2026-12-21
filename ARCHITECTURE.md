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

## Offline rendering and desktop playback

### Offline lane — deterministic authority

Offline rendering is the reference path for reproducibility. A render is determined by the project graph, source fingerprints, seed, plugin versions and render settings. A change to any of these inputs changes the receipt. Golden fixtures and tolerance-aware tests distinguish exact integer/fixed-point processing from floating-point DSP where platform variance is expected.

### Playback Deck — local preview lane

The Qt desktop Playback Deck uses QMediaPlayer and QAudioOutput to play user-selected local files through the system audio backend. It provides a bounded queue, play/pause/stop/previous/next, seeking, volume/mute, playback speed, output selection, shuffle/repeat, local M3U playlists and drag-and-drop. PCM16 WAV files accepted by the existing bounded C11 reader receive an asynchronous min/max waveform preview.

This is a file-listening and sample-audition surface. It does not feed the offline renderer, implement a multitrack arrangement timeline, record live input, host VST/AU plugins, fetch remote media or install/control audio drivers. Codec support follows the installed Qt Multimedia platform backend.

### Future DSP callback boundary

An in-process real-time DSP callback is not provided by the Playback Deck. Any future callback must have a separate implementation and verification gate; it must not allocate memory, block on locks, perform filesystem/network I/O or wait for UI work.

## Ownership boundaries

- **VentuSample owns all audio/DSP modules** across the ecosystem. DSP, sample generators, music-style models, mastering, audio diagnostics and local sample-audition UX belong here rather than in Pytyliki, Reaper or OPlague.
- **Reaper** may provide a scripting/expression interface and compile automation; it does not own audio buffers or the audio callback.
- **Pytyliki** may provide a validated processor profile for selecting safe render strategies. A benchmark score never changes audio output semantics automatically.
- Qt Multimedia selects an available system audio output for local playback. VentuSample does not implement, install or configure audio drivers.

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
