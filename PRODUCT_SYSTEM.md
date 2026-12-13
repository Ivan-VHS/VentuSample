# VentuSample — Complete Product System

## Product boundary

**VentuSample** is the dedicated audio-production and deterministic sample-generation environment. Its primary application is the **VentuSample Workstation**. This repository owns all audio generation, chopping, synthesis, DSP, musical time, routing, analysis, rendering and sample-pack export across the Ivan-VHS ecosystem.

## Canonical application stack

```text
VentuSample Workstation — project hub, arrangement, sound design and export
  ├─ Crate Browser / Project Manager
  ├─ Chop Desk — slicing and sample mapping
  ├─ Pocket Editor — groove, timing and patterns
  ├─ Tone Lab — sampler, synthesis and modulation
  ├─ Route Graph — buses, effects and routing
  ├─ Meter Room — analysis and diagnostics
  └─ Print Queue — deterministic render and export
Application services — session, preset, asset, render and undo/history
Audio frameworks — sample clock, event scheduler, plugin and routing APIs
DSP core — voices, envelopes, filters, saturation, modulation and meters
Platform layer — audio device adapters, filesystem and GUI toolkit
Data layer — project graph, source fingerprints, presets and render receipts
Helper tools — batch renderer, pack validator, waveform inspector and converter
```

## Main application and helper tools

- **Workstation** is the primary interface and single project centre.
- **Chop Desk** handles non-destructive slicing, transient markers, pitch and playback mapping.
- **Pocket Editor** handles musical time, swing, groove and pattern variation.
- **Tone Lab** handles voices, synthesis, filters and modulation.
- **Route Graph** represents signal flow and validates cycles and latency.
- **Meter Room** measures peak, RMS, loudness, crest and phase.
- **Print Queue** renders projects offline and exports packs with manifests.
- Small utilities are thin front ends over shared audio libraries; they do not maintain separate DSP implementations.

## Visual and interaction system

Use the shared `design-system/` tokens and the Ivan-VHS black / white / yellow identity. The product may use waveform and spectral colors where they carry audio meaning; those semantic colors are not replaced by brand yellow. Keep editing surfaces calm and dense, with precise alignment, high-contrast transport state, clear selection and accessible numeric controls.

Separate real-time preview from offline print in both UI and receipts. The interface must show latency, sample rate, buffer state, missing sources, clipping, render progress and cancellation. Do not perform blocking disk or network work on the audio callback.

## Frameworks and subsystem ownership

The audio engine owns the deterministic offline lane and bounded real-time lane. The real-time callback must not allocate, block on locks, perform filesystem/network IO or wait for UI work. Control changes cross bounded queues and apply at safe block boundaries. A print receipt records source fingerprints, graph state, seed, parameters, tool/plugin versions and output hashes.

No other repository may host a competing DSP engine. Reaper may provide automation-language integration; Pytyliki may supply optional hardware evidence; DAK may supply OS audio-device services. VentuSample remains the source of truth for audio behavior.

## Completion gates

A DSP feature needs numerical tests, boundary tests, deterministic fixtures and real-time safety review. A workstation feature needs keyboard, accessibility, persistence, undo and recovery tests. An export feature is complete only when its output and receipt can be independently verified. Never equate a rendered mockup with a working audio path.
