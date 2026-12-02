# VentuSample documentation

> **Editorial revision · 2026-11-28:** Documentation navigation and editorial presentation refreshed; existing authorship, licenses and upstream notices remain unchanged.
> **Shared editorial profile:** [Psychoporter 666 Documentation Style v1.1](https://github.com/Ivan-VHS/DAK/blob/main/docs/PSYCHOPORTER_DOCUMENTATION_STYLE_V1.md) — presentation is shared; VentuSample's audio and DSP contracts remain specific to this repository.


> **Psychoporter 666 documentation profile v1.0** · Reviewed 2026-11-25 (UTC)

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

Offline DSP, asset ownership, format limits and implemented behavior must be checked against source, schemas and tests. The index is navigation, not proof of implementation.

## Related mathematical research

- [Vyunenko Theory K3 v0.4.0 — external research reference](VYUNENKO_K3_RESEARCH_REFERENCE.md) — mathematical context only; no audio/DSP runtime dependency.
