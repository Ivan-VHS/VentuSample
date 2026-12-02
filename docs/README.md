# VentuSample documentation

> **Psychoporter 666 documentation profile v1.0** · Reviewed 2026-11-25 (UTC)

Start with the [project README](../README.md) for build options, offline-only processing scope and pack contracts. The [documentation map](INFORMATION_ARCHITECTURE.md) links the full catalogue.

## Key references

- [Features and maturity](FEATURES.md) — generator, offline DSP and desktop status.
- [CRATE Production Suite](CRATE_PRODUCTION_SUITE.md) — hip-hop beatmaking rooms, production checks and starter presets; [Russian edition](CRATE_PRODUCTION_SUITE_RU.md).
- [Hip-Hop Preset Crate](../examples/hip-hop-presets/README.md) — four loadable beatmaking starters.
- [Architecture](ARCHITECTURE.md) — processing pipeline and data ownership.
- [Quantum Audio Engine](QUANTUM_AUDIO_ENGINE.md) — offline rendering behavior.
- [MIDI and resampling](MIDI_AND_RESAMPLING.md) — import and conversion boundaries.
- [Plugin interfaces](PLUGINS.md) — offline DSP extension model.
- [Source integration](SOURCE_INTEGRATION.md) — asset provenance and licensing rules.
- [NEXUS audio profile](NEXUS_AUDIO_PROFILE_V1.md) — offline processing ownership and companion-tool integration.
- [Reaper offline-render policy](REAPER_OFFLINE_RENDER_POLICY.md) — bounded render descriptors, deterministic pack metadata and explicit offline-only scope.
- [Source and licensing rules](SOURCE_INTEGRATION.md)

## Core documents

| Document | Purpose |
|---|---|
| [Architecture](ARCHITECTURE.md) | Renderer, DSP stages, parameter flow and output contracts |
| [Features](FEATURES.md) | Capability inventory and maturity boundaries |
| [OCTA-8](OCTA8.md) | Native C++20 typed-value contract and adapter |
| [MIDI and resampling](MIDI_AND_RESAMPLING.md) | Bounded MIDI parser and offline sample-rate conversion |
| [Offline spectrum analysis](OFFLINE_SPECTRUM_ANALYSIS.md) | Bounded C11 FFT and spectral descriptors |
| [Quantum Audio Engine](QUANTUM_AUDIO_ENGINE.md) | Typed module catalogue and reusable offline kernels |
| [Plugins](PLUGINS.md) | Built-in tools, C++20 plugin contract and metadata-only discovery |
| [Source integration](SOURCE_INTEGRATION.md) | WAV import constraints and source-rights requirements |
| [Reaper pack audit](REAPER_PACK_AUDIT.md) | Manifest-only interoperability with Reaper |
| [Visual documentation standard](README_VISUAL_STANDARD.md) | README layout, screenshots, diagrams, accessibility and publication gates |
| [Contributing](../CONTRIBUTING.md) | Local build, tests and pull-request requirements |

## Shared engineering rules

- [Unified documentation standard](UNIFIED_DOCUMENTATION_STANDARD.md)
- [Engineering evolution framework](ENGINEERING_EVOLUTION_FRAMEWORK.md)
- [Repository evolution directives](REPOSITORY_EVOLUTION_DIRECTIVES.md)

Offline DSP, asset ownership, format limits and implemented behavior must be checked against source, schemas and tests. The index is navigation, not proof of implementation.
