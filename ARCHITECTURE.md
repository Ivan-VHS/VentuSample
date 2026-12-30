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

These are domain modules under one audio engine, not separate applications. The Playback Deck is a desktop presentation adapter over local file playback; it is not a competing audio engine.

## Offline rendering and desktop playback

The reusable offline synthesis primitives live in `src/procedural_synthesis.*` and are linked into `ventusample_core`:

- `AudioFormat` and non-owning interleaved `AudioBlock` validate bounded sample dimensions; block gain and clear operations work in caller-owned memory.
- `PolyBlepOscillator` provides sine, PolyBLEP saw/square, triangle and seeded white-noise waveforms.
- `AdsrEnvelope` uses explicit sample-counted Attack, Decay, Sustain and Release transitions.
- `renderKick` writes a seeded mono kick into caller-owned memory, with parameter checks and a ten-second render bound.

### Playback Deck — local preview lane

The Qt desktop's Playback Deck uses QMediaPlayer and QAudioOutput to play user-selected local audio files through the system audio backend. It provides a bounded queue, transport, seeking, volume, output selection, speed, shuffle/repeat and local M3U playlists. It can show a min/max waveform envelope for PCM16 WAV files using the existing bounded C11 WAV reader.

Playback is a separate file-preview surface. It does not route audio through the offline renderer, claim a low-latency DSP callback, record microphone/line input, provide a multitrack arrangement, host VST/AU plugins, load drivers or fetch remote media. Codec availability follows the installed Qt Multimedia platform backend.

### Future DSP callback boundary

A future in-process real-time DSP callback, if implemented as a separate decision, must not allocate memory, block on locks, perform filesystem or network I/O, or wait on UI work. Control changes would cross a bounded queue and apply at safe block boundaries. The existence of the Playback Deck does not satisfy or imply this callback contract.

**Offline lane:** canonical reproducibility. Output is determined by project graph, source hashes, seed, plug-in versions and render settings. Golden fixtures distinguish exact integer/fixed-point paths from floating-point tolerances.

- **VentuSample owns all audio/DSP modules** across the ecosystem. DSP, sample generators, music-style models, mastering, audio diagnostics and audio audition UX belong here rather than in Pytyliki, Reaper or OPlague.
- **Reaper** may provide a scripting/expression interface and compile automation; it does not own audio buffers or the audio callback.
- **Pytyliki** may provide a validated processor profile for selecting safe render strategies. A benchmark score never changes audio output semantics automatically.
- The host OS and Qt Multimedia provide the system audio-output adapter; VentuSample does not install, configure or implement audio drivers.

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
