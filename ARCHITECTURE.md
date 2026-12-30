# VentuSample — System Core

**VentuSample** is the ecosystem's sole owner of audio production, sample generation, music analysis, DSP, routing and rendering. **VentuSample Workstation** is the project centre. A production session is one versioned **CrateGraph**.

## One production graph

```text
Source → Chop → Pocket → Sound Design → Arrangement → Mix → Print
```

## Compact audio model

| Core part | Responsibility |
|---|---|
| **Crate** | Project sources, metadata, presets, seed, graph and history. |
| **Chop Desk** | Non-destructive slicing, transient marks, pitch/playback mapping. |
| **Pocket Engine** | Musical time, groove, swing and rhythmic variation. |
| **Tone Lab** | Sampler voices, synthesis, filters, saturation and modulation. |
| **Route Graph** | Explicit buses/effects with cycle and latency checks. |
| **Print Engine** | Deterministic offline rendering and export. |
| **Meter Room** | Peak, RMS, loudness, crest and phase diagnostics. |
| **Session Receipt** | Source fingerprints, graph, seed, versions, parameters and output hashes. |

These are cohesive modules inside one audio engine—not standalone competing applications.

## Procedural synthesis core

The reusable offline synthesis primitives live in `src/procedural_synthesis.*` and are linked into `ventusample_core`:

- `AudioFormat` and non-owning interleaved `AudioBlock` validate bounded sample dimensions; block gain and clear operations work in caller-owned memory.
- `PolyBlepOscillator` provides sine, PolyBLEP saw/square, triangle and seeded white-noise waveforms.
- `AdsrEnvelope` uses explicit sample-counted Attack, Decay, Sustain and Release transitions.
- `renderKick` writes a seeded mono kick into caller-owned memory, with parameter checks and a ten-second render bound.

These operations do not allocate during sample/block processing. Buffer ownership and file output remain in the offline render/orchestration layer. This module is not a live device callback, VST/AU host or driver.

## Offline rendering and desktop playback

**Offline lane:** canonical reproducibility. Output is determined by project graph, source hashes, seed, plug-in versions and render settings. Golden fixtures distinguish exact integer/fixed-point paths from floating-point tolerances.

**Realtime lane:** hard real-time callback. No allocation, blocking locks, filesystem/network I/O or waits for UI work. Control changes cross bounded queues and apply at safe block boundaries. Preview may approximate but is visibly distinct from final print.

### Playback Deck — local preview lane

The Qt desktop Playback Deck uses QMediaPlayer and QAudioOutput to play user-selected local files through the system audio backend. It provides a bounded queue, play/pause/stop/previous/next, seeking, volume/mute, playback speed, output selection, shuffle/repeat, local M3U playlists and drag-and-drop. PCM16 WAV files accepted by the existing bounded C11 reader receive an asynchronous min/max waveform preview.

This is a file-listening and sample-audition surface. It does not feed the offline renderer, implement a multitrack arrangement timeline, record live input, host VST/AU plugins, fetch remote media or install/control audio drivers. Codec support follows the installed Qt Multimedia platform backend.

### Future DSP callback boundary

An in-process real-time DSP callback is not provided by the Playback Deck. Any future callback must have a separate implementation and verification gate; it must not allocate memory, block on locks, perform filesystem/network I/O or wait for UI work.

Workstation groups project/crate management, chopping, pocket, tone, routing, meters and print queue around one session graph. Reaper may provide scripting/expressions, but does not own audio buffers or callbacks. Pytyliki may provide validated processor profiles, never output semantics. DAK may provide platform audio services; VentuSample keeps the portable engine and host adapters. No competing audio/DSP engine belongs elsewhere in the ecosystem.

- **VentuSample owns all audio/DSP modules** across the ecosystem. DSP, sample generators, music-style models, mastering, audio diagnostics and local sample-audition UX belong here rather than in Pytyliki, Reaper or OPlague.
- **Reaper** may provide a scripting/expression interface and compile automation; it does not own audio buffers or the audio callback.
- **Pytyliki** may provide a validated processor profile for selecting safe render strategies. A benchmark score never changes audio output semantics automatically.
- Qt Multimedia selects an available system audio output for local playback. VentuSample does not implement, install or configure audio drivers.

Connect one chop→pocket→print path through the shared engine; emit a Session Receipt and reproduce it in CI. Verify callback allocation/lock constraints, queue overflow, graph cycles, channel layouts and latency accounting.

- Same Crate inputs reproduce the offline render within declared numeric tolerance.
- Realtime callbacks remain bounded and non-blocking.
- Ordinary editing never destructively rewrites source media.
- Musical time supports tempo and meter maps, not one forced BPM.
- Audio/DSP ownership stays in VentuSample.


## Modular-monolith realization contract

VentuSample is one offline audio-production product with one authoritative CrateGraph and one shared audio engine. Crate, Chop Desk, Pocket Engine, Tone Lab, Route Graph, Print Engine and Meter Room are cohesive modules in that engine—not separate applications that reimplement session or DSP semantics.

- Keep session state, graph evaluation, audio formats, DSP primitives and render semantics canonical in the shared core.
- Workstation UI, CLI, preview playback, file-format adapters and optional companion tools consume the same session and engine contracts; they do not maintain competing audio graphs.
- Preserve the offline-first production path. Real-time callback boundaries remain bounded and non-blocking; general control-plane I/O, project persistence and UI work stay outside the callback.
- Use the existing root CMake graph as the single native composition point. Build the core once, then attach desktop and platform adapters without compiling a second DSP implementation.
- Retire duplicate algorithms only after deterministic audio fixtures, render-hash comparisons, graph/latency tests and project-format compatibility checks pass.

A monolithization change is complete only when a saved CrateGraph renders consistently through the supported print and preview paths, with stable output and no parallel audio-domain authority.


## Implementation map and verification evidence

**Document status:** architecture reference for the audio-production product. Offline generation/rendering, preview playback and live device I/O are separate execution modes and must be verified separately.

| Concern | Implementation | Test or validation source |
|---|---|---|
| Procedural synthesis primitives | [src/procedural_synthesis.cpp](src/procedural_synthesis.cpp), [src/procedural_synthesis.hpp](src/procedural_synthesis.hpp) | [tests/test_procedural_synthesis.cpp](tests/test_procedural_synthesis.cpp) |
| Audio production analysis | [src/analysis](src/analysis/) | [automation/reaper/render_quality_metrics_tests.rpr](automation/reaper/render_quality_metrics_tests.rpr) |
| Cross-product audio handoff | [integrations/dind](integrations/dind/) | [integrations/dind/tests/test_audio_handoff.py](integrations/dind/tests/test_audio_handoff.py) |
| Native build and test graph | [CMakeLists.txt](CMakeLists.txt) | Native test targets are registered through the CMake build. |

The linked source and test files were confirmed in the repository tree on 2026-12-30. Tests were not executed as part of this editorial change. A procedural-synthesis unit test does not establish live-device stability, plugin compatibility or real-time deadline compliance.

## Audio execution boundaries and edge cases

| Situation | Contract to preserve |
|---|---|
| Offline print | The render consumes a defined session graph, format profile, parameter set and random seed. Record these inputs with the output receipt. |
| Preview playback | Preview is a consumer of the same session/DSP semantics; it must not silently create a second routing or parameter model. |
| Live device I/O | Device callbacks must remain bounded and non-blocking. File I/O, project persistence, UI work and network/provider calls stay outside the callback. The callback boundary remains a separately qualified capability. |
| Invalid audio block | Reject invalid frame/channel dimensions and unsupported format combinations before processing caller-owned buffers. |
| Invalid route graph | Report cycles, unresolved nodes or incompatible connections before rendering; do not produce a partial print as though the graph were valid. |
| Missing provider or plugin | Report the unavailable provider and affected route. Do not silently replace a requested effect or instrument with a different implementation. |
| Render cancellation or failure | Preserve a failed/incomplete result state and do not publish the output as a successful print. |

Keep sample rate, channel layout, frame count, sample representation, units, seed and processor order explicit in documents that define audio behavior. A visually present transport or mixer control is not evidence that every corresponding live audio path is implemented.


## Session-to-render state flow

```mermaid
flowchart LR
    A[Create or open Crate] --> B[Edit source and chops]
    B --> C[Build arrangement and route graph]
    C --> D[Validate formats, effects and graph]
    D -->|valid| E[Offline print]
    D -->|invalid| X[Diagnostics; no successful render state]
    E --> F[Render receipt and output hash]
    F --> G[Review meters and export]
```

A preview or playback session is a separate consumer of the project and audio-engine contracts; it must not be treated as proof that the deterministic offline print path or a real-time device callback has passed its own verification.
