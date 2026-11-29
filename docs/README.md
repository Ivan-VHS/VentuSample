# VentuSample documentation


## 🧸 Kids’ Corner

**What is this?** This page is a map of VentuSample’s guides. It points to the generator, audio processing, desktop app and preset instructions.

**How do I use it?** Choose one topic and open its page. Start with the main README to see what is already implemented and what is still partial.

**Remember:** Offline rendering means the program makes a file; it does not promise live, real-time audio playback.

**Little dictionary:** index = a table of contents; render = make an audio file; DSP = digital sound processing.


> **Psychoporter 666 documentation profile v1.0** · Reviewed 2026-11-25 (UTC)

Start with the [project README](../README.md) for build options, offline-only processing scope and pack contracts. The [documentation map](INFORMATION_ARCHITECTURE.md) links the full catalogue.

## Key references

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