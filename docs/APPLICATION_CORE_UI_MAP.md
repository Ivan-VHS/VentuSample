# VentuSample — Application Core & UI Reachability Map

## Product boundary

**One product:** VentuSample Workstation.  
**Canonical session model:** CrateGraph.  
**Domain core:** C++20 application/session services plus the authoritative C11 DSP implementation.  
**Native shell:** Qt 6 Widgets, launched from `src/main.cpp`.

Sampler, generator, analysis, arrangement, mixer, plug-in and export functions are internal Workstation modules. They must not become separate product shells.

## Application kernel

The Workstation kernel owns project/session lifecycle, module/plugin registration, command routing, undo/redo, background task scheduling, audio-device state, settings, cancellation and render receipts. The CrateGraph/session facade is the single source of truth for UI, CLI and automation.

## Module-to-UI map

| Module | Main UI destination | Required reachable actions |
|---|---|---|
| Library and Import | Crate Browser | Import, tag, search and inspect samples with provenance |
| Chop / Resample | Sample Editor | Slice, audition, map and export derived samples |
| Tempo / Groove | Groove Desk | Set tempo, meter, swing and timing grids |
| Sampler / Synthesis | Instrument Rack | Configure voices, synthesis, filters and modulation |
| Arrangement | Timeline | Create/edit clips, tracks, routing and automation |
| Mixer | Mixer | Inspect levels, buses, routing and processing |
| Audio Analysis | Analysis | Peak, RMS, loudness, crest, phase and waveform inspection |
| Offline Print | Render / Export | Configure, cancel and verify deterministic offline renders |
| Script / Pack tools | Creative Tools | Reach audio scripts, CineForge and pack-generation workflows |
| Optional DAW surface | DAW Workbench | Open the integrated DAW view through the same session model |

## Real-time boundary

Real-time callbacks never allocate, block, access files/network or wait for UI work. Offline rendering and real-time processing share domain models but retain separate execution policies. The UI only edits session state through bounded commands.

## Native rules

Keep the main Workstation in Qt Widgets/QPainter. Do not add a web runtime. Keep all audio/DSP ownership here; other repositories integrate by versioned asset/receipt contracts.

## Completion gate

Generate the feature/action registry from the actual C++/C11 services and plug-in catalog. Every implemented user capability must have a page, command, parameter editor, result/status view and tests. Verify project serialization, device loss, render cancellation, empty crates, export failure and audio-thread safety.