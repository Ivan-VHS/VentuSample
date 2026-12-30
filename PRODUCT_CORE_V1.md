# VentuSample — Deterministic Sample-to-Arrangement Workstation

**Document type:** Product Core contract v1  
**Status:** Architecture target and consolidation guide; the existing DAW foundation and the explicitly documented V1 limitations remain authoritative.

## Signature feature

VentuSample turns a creative brief and explicit musical parameters into usable sample material and a multitrack production. Its defining feature is the **sample-to-arrangement workflow**: generation, source/chop handling, processing, recording, mixing and print share one audio-project model.

## Canonical product flow

1. Capture a creative brief, then resolve it into explicit reproducible generation parameters.
2. Generate or import bounded audio material and preserve its source, settings and provenance.
3. Organize samples, chops, takes and presets in the canonical project/library model.
4. Arrange material on tracks and clips, route it through buses and process it with ordered native effects.
5. Play or record only through explicitly selected audio devices and user-armed transport actions.
6. Render or print the project through the shared mastering/output path and verify the resulting file.

## One audio core

- **Generation core:** owns deterministic parameter interpretation, sample creation and generation history.
- **Project/arrangement core:** owns tracks, clips, takes, routing, gain/pan, processor order and project-level state.
- **DSP and render core:** owns audio processing, meters, offline print and output validation.
- **Studio UI and automation:** are adapters over these shared services; generation and DAW screens must not maintain separate project truths.
- **Device and plug-in adapters:** isolate host APIs and optional VST3 support behind explicit capability checks.

## Integration rules

- VentuSample is the canonical owner of audio-production and sample-generation engines in the Ivan-VHS project family. Peer repositories should consume versioned media/project contracts rather than cloning these engines.
- The creative brief may guide a workflow, but explicit parameters remain authoritative for deterministic rendering.
- Keep import, generation, playback, recording, processing and print as distinct operations over one project model.
- Preserve sample rate, channel layout, bit depth, timing and processing metadata at every boundary.
- Optional hardware or plug-in support must be reported as unavailable unless a compatible backend is present.
- Reuse the existing sample, project, DSP and mastering modules before creating a parallel audio subsystem.

## Acceptance gates

- A saved generation request can be reproduced from its explicit parameter set within the defined deterministic scope.
- Imported and generated clips use the same project/arrangement representation.
- Track, bus, take and processor state is validated before playback or print.
- Device selection and record-arm state are explicit; opening a project cannot silently start recording.
- Offline print reports format, peak and failure information and is checked against reference fixtures.
- GUI, CLI, tests and any automation use the same project contracts.

## Product boundary

VentuSample is the family's dedicated audio production workstation. It must not claim full parity with mature DAWs where documented V1 gaps remain—for example project recovery, undo/redo, waveform editing, MIDI, automation editors, plug-in state persistence or automatic delay compensation until those features are implemented and verified.
