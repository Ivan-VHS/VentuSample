# VentuSample documentation

**Documentation review:** 2026-11-27 UTC · **Project version:** 0.2.0 · **Runtime:** offline C++20 audio core.

Start with the [root README](../README.md) in your preferred language for build commands, supported file formats, size limits, offline-only behavior and feature boundaries. The [Information Architecture](INFORMATION_ARCHITECTURE.md) page catalogs the complete library.

## Core technical references

- [Features and maturity](FEATURES.md) — generator, offline DSP and desktop status.
- [CRATE Production Suite](CRATE_PRODUCTION_SUITE.md) — hip-hop beatmaking rooms, production checks and starter presets; [Russian edition](CRATE_PRODUCTION_SUITE_RU.md).
- [Hip-Hop Preset Crate](../examples/hip-hop-presets/README.md) — four loadable beatmaking starters.
- [Architecture](ARCHITECTURE.md) — processing pipeline and data ownership.
- [Rhythmic Pattern Exploration v1](RHYTHMIC_PATTERN_EXPLORATION_V1.md) — proposed offline audio profile for repetition, grouping, pulse and duration.
- [Quantum Audio Engine](QUANTUM_AUDIO_ENGINE.md) — offline rendering behavior.
- [MIDI and resampling](MIDI_AND_RESAMPLING.md) — import and conversion boundaries.
- [Plugin interfaces](PLUGINS.md) — offline DSP extension model.
- [Source integration](SOURCE_INTEGRATION.md) — asset provenance and licensing rules.
- [NEXUS audio profile](NEXUS_AUDIO_PROFILE_V1.md) — offline processing ownership and companion-tool integration.
- [Reaper neural audio contract v1](REAPER_NEURAL_AUDIO_CONTRACT_V1.md) — deterministic offline worker profiles; no callback execution or audio upload.

## Core documents

- [Audio pipeline and DSP](clusters/audio-dsp.md) · [Studio, presets and plugin workflows](clusters/studio-workflows.md)
- [Architecture and runtime contracts](clusters/architecture-runtime.md) · [UI and visual system](clusters/ui-visual.md)
- [Quality and engineering evidence](clusters/quality-engineering.md) · [Integration, governance and planning](clusters/integration-governance.md)

## Shared standards

- [Unified documentation standard](UNIFIED_DOCUMENTATION_STANDARD.md)
- [Engineering baseline](ENGINEERING_BASELINE.md)
- [Contributing](../CONTRIBUTING.md) · [Security](../SECURITY.md)

## Evidence and rights

Rendering is offline; optional Qt 6 desktop support does not establish a real-time audio host. Distinguish deterministic pattern generation from objective audio quality, peak/RMS metrics from subjective sound, and manifest metadata validation from waveform verification. Imported audio remains untrusted and subject to input bounds. Users remain responsible for rights to samples and generated packs.
