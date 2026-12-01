# VentuSample documentation

> **Psychoporter 666 documentation profile v1.0** · Reviewed 2026-11-25 (UTC)

Start with the [project README](../README.md) for build options, offline-only processing scope and pack contracts. The [documentation map](INFORMATION_ARCHITECTURE.md) links the full catalogue.

## Repository OS integration

- [Repository OS audio adapter v1](REPOSITORY_OS_ADAPTER_V1.md) — wraps existing pack v1/v2 as offline content artifacts with byte-level provenance and explicit rights/reproducibility limits.
- [Repository OS artifact schema](../schemas/ventusample.repository-os-artifact.v1.schema.json) — versioned audio-content artifact envelope; original pack schemas remain unchanged.

## Key references

- [Genre contracts v1](GENRE_CONTRACTS.md) — style envelopes, advisory/strict checks and versioned export report.
- [Features and maturity](FEATURES.md) — generator, offline DSP and desktop status.
- [Offline mastering](MASTERING.md) — linked lookahead true-peak limiter, DC handling, bounds and report contract.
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

- [Reaper + Pytyliki migration inventory](REAPER_PYTYLIKI_MIGRATION.md) — musical/native ownership, source baseline and migration acceptance gates.

## Browse by topic

- [Audio pipeline and DSP](clusters/audio-dsp.md)
- [Studio and plugin workflows](clusters/studio-workflows.md)
- [Architecture and runtime](clusters/architecture-runtime.md)
- [UI and accessibility](clusters/ui-visual.md)
- [Quality and evidence](clusters/quality-engineering.md)
- [Integration and governance](clusters/integration-governance.md)

## Shared engineering rules

- [Unified documentation standard](UNIFIED_DOCUMENTATION_STANDARD.md)
- [Engineering evolution framework](ENGINEERING_EVOLUTION_FRAMEWORK.md)
- [Repository evolution directives](REPOSITORY_EVOLUTION_DIRECTIVES.md)

Offline DSP, asset ownership, format limits and implemented behavior must be checked against source, schemas and tests. The index is navigation, not proof of implementation.

- [PROJECT LADDER](PROJECT_LADDER.md) — project evolution and maturity reference.