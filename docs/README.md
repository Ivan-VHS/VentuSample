# VentuSample documentation

> **Psychoporter 666 documentation profile v1.0** · Reviewed 2026-12-02 (UTC)

Start with the [project README](../README.md) for build options, offline-only processing scope and pack contracts. The [documentation map](INFORMATION_ARCHITECTURE.md) links the full catalogue.

- [Architectural restructuring program v1](ARCHITECTURAL_RESTRUCTURING_PROGRAM_V1.md) — repository-specific module boundaries, dependency direction, migration gates and acceptance criteria.
- [Module-boundary registry](../.architecture/module-boundaries.v1.json) — independent genre/router libraries, aggregate core edges and remaining monoliths.

- [Source decomposition v1](SOURCE_DECOMPOSITION_V1.md) — independent evidence and Reaper bridge libraries alongside the offline DSP core.

## Engineering governance

- [Engineering governance v1](ENGINEERING_GOVERNANCE_V1.md) — CMake SSOT, CTest, file hygiene and release evidence.
- [Architecture Decision Records](adr/README.md) — offline-core/Qt and deterministic DSP decisions.
- [Mathematical traceability](../math/README.md) — numeric and signal-processing contracts.
- [Architectural restructuring](ARCHITECTURAL_RESTRUCTURING_PROGRAM_V1.md) — component ownership and migration gates.

## Implementation maturity

The current source contract marks seeded generation, the bounded PCM16 WAV workflow, Reaper pack exchange and offline DSP routing as implemented. The Qt 6 desktop target and genre-contract v1 remain partial: desktop verification is separately gated, and genre scoring does not perform automatic recognition. Keep the offline-rendering boundary explicit when describing workflows.

## Key references

- [Genre contracts v1](GENRE_CONTRACTS.md) — style envelopes, advisory/strict checks and versioned export report.
- [Sonic Language v1](SONIC_LANGUAGE_V1.md) — exact descriptive vocabulary for musical identity, palette, articulation, structure and expression.
- [Features and maturity](FEATURES.md) — generator, offline DSP and desktop status.
- [Offline mastering](MASTERING.md) — linked lookahead true-peak limiter, DC handling, bounds and report contract.
- [CRATE Production Suite](CRATE_PRODUCTION_SUITE.md) — hip-hop beatmaking rooms, production checks and starter presets; [Russian edition](CRATE_PRODUCTION_SUITE_RU.md).
- [Hip-Hop Preset Crate](../examples/hip-hop-presets/README.md) — four loadable beatmaking starters.
- [Architecture](ARCHITECTURE.md) — processing pipeline and data ownership.
- [Sound Truth Duties v1](SOUND_TRUTH_DUTIES_V1.md) — twenty named audio duties mapped to bounded C11 offline DSP APIs and a Reaper control contract.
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