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

## Two execution lanes

**Offline lane:** canonical reproducibility. Output is determined by project graph, source hashes, seed, plug-in versions and render settings. Golden fixtures distinguish exact integer/fixed-point paths from floating-point tolerances.

**Realtime lane:** hard real-time callback. No allocation, blocking locks, filesystem/network I/O or waits for UI work. Control changes cross bounded queues and apply at safe block boundaries. Preview may approximate but is visibly distinct from final print.

Project files are versioned and migratable. Source media is referenced by stable identity plus content hash; transforms are non-destructive. Generators expose bounded parameters and explicit seed policy. Plug-in contracts declare version, channel layout, latency, precision and real-time safety. Unsafe plug-ins are excluded from the realtime lane.

## Product and ownership

Workstation groups project/crate management, chopping, pocket, tone, routing, meters and print queue around one session graph. Reaper may provide scripting/expressions, but does not own audio buffers or callbacks. Pytyliki may provide validated processor profiles, never output semantics. DAK may provide platform audio services; VentuSample keeps the portable engine and host adapters. No competing audio/DSP engine belongs elsewhere in the ecosystem.

## Verification and invariants

Connect one chop→pocket→print path through the shared engine; emit a Session Receipt and reproduce it in CI. Verify callback allocation/lock constraints, queue overflow, graph cycles, channel layouts and latency accounting.

- Same Crate inputs reproduce the offline render within declared numeric tolerance.
- Realtime callbacks remain bounded and non-blocking.
- Ordinary editing never destructively rewrites source media.
- Musical time supports tempo and meter maps, not one forced BPM.
- Audio/DSP ownership stays in VentuSample.
