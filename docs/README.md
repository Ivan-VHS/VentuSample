# VentuSample documentation

The root [README](../README.md) is the product entry point for the deterministic offline-rendering workflow, supported formats, build commands and execution boundaries. The [VentuSample Studio screenshot](../assets/screenshots/ventusample-studio.png) is a captured application view; the workflow graphic is supplemental and does not imply real-time playback.

## Start here

- [Feature matrix](FEATURES.md) — generator, offline DSP, pack formats and desktop maturity.
- [Architecture](ARCHITECTURE.md) — ownership and signal/data flow.
- [CRATE Production Suite](CRATE_PRODUCTION_SUITE.md) — sample selection, chopping, groove, texture and export workflow.
- [Hip-Hop Preset Crate](../examples/hip-hop-presets/README.md) — deterministic starting presets.
- [Creative Session v1](VENTUSAMPLE_CREATIVE_SESSION_V1.md) — native session record and canonical serializer; automatic generator/UI persistence is not yet connected.

- [LCO offline environmental sonification profile](ENVIRONMENTAL_SONIFICATION_LCO_V1.md) — optional deterministic offline sonification of explicitly supplied, non-identifying environmental time-series; no live capture or real-time alarm behavior.
- [Audio Archive Evidence v1](../schemas/ventusample.audio-archive.v1.schema.json) — sidecar to the canonical pack.v2 manifest for rights, lineage, integrity and replay verification.
- [LCO scientific continuity NEXT-10](engineering/next10/lco-scientific-continuity-v1.md) — ten evidence-gated repository-specific stages, dependencies, risks and Known/Inferred/Unknown status.

- [Offline mastering](MASTERING.md) — bounded dynamics, true-peak handling and report contract.
- [Integrated loudness](AUDIO_LOUDNESS.md) — BS.1770-5 measurement and manifest fields.
- [Quantum Audio Engine](QUANTUM_AUDIO_ENGINE.md) — offline DSP module library and UI workflow.
- [Ventu Audio Script v1](VENTU_AUDIO_SCRIPT_V1.md) — bounded declarative offline DSP chains.
- [MIDI and resampling](MIDI_AND_RESAMPLING.md) — supported import/conversion behavior.
- [Plugin interfaces](PLUGINS.md) — reviewed in-process offline handler model; no automatic shared-library loading.
- [Source integration](SOURCE_INTEGRATION.md) — source-asset provenance, licensing and reproducibility.
- [Mathematical and DSP specifications](../math/README.md) — numeric and signal-processing contracts.

## Verification and governance

- [Deterministic seed streams](DETERMINISTIC_SEED_STREAMS_V1.md) — reproducible random domains and per-file seed metadata.
- [Engineering baseline](ENGINEERING_BASELINE.md) — CMake/CTest and release evidence.
- [Engineering governance](ENGINEERING_GOVERNANCE_V1.md) — source of truth, file hygiene and ownership.
- [Architectural restructuring](ARCHITECTURAL_RESTRUCTURING_PROGRAM_V1.md) — component ownership and migration gates.
- [Architecture Decision Records](adr/README.md) — accepted offline-core, DSP and desktop boundaries.
- [Contribution guide](../CONTRIBUTING.md) · [Security policy](../SECURITY.md).

## Browse by topic

- [Audio pipeline and DSP](clusters/audio-dsp.md)
- [Studio, presets and plugin workflows](clusters/studio-workflows.md)
- [Architecture and runtime contracts](clusters/architecture-runtime.md)
- [UI and visual system](clusters/ui-visual.md)
- [Quality and engineering evidence](clusters/quality-engineering.md)
- [Integration, governance and planning](clusters/integration-governance.md)

## Documentation rule

**Little dictionary:** index = a table of contents; render = make an audio file; DSP = digital sound processing.


> **Psychoporter 666 documentation profile v1.0** · Reviewed 2026-11-25 (UTC)

Start with the [root README](../README.md) in your preferred language for build commands, supported file formats, size limits, offline-only behavior and feature boundaries. The [Information Architecture](INFORMATION_ARCHITECTURE.md) page catalogs the complete library.

## Repository OS integration

- [Repository OS audio adapter v1](REPOSITORY_OS_ADAPTER_V1.md) — wraps existing pack v1/v2 as offline content artifacts with byte-level provenance and explicit rights/reproducibility limits.
- [Repository OS artifact schema](../schemas/ventusample.repository-os-artifact.v1.schema.json) — versioned audio-content artifact envelope; original pack schemas remain unchanged.

- [Brand positioning and market communication](BRAND_POSITIONING_V1.md) — creator audience, offline product identity and source-rights boundaries.
## Key references

- [Features and maturity](FEATURES.md) — generator, offline DSP and desktop status.
- [Offline mastering](MASTERING.md) — linked lookahead true-peak limiter, DC handling, bounds and report contract.
- [Integrated loudness](AUDIO_LOUDNESS.md) — BS.1770-5 gating, LUFS manifest field and measurement limits.
- [CRATE Production Suite](CRATE_PRODUCTION_SUITE.md) — hip-hop beatmaking rooms, production checks and starter presets; [Russian edition](CRATE_PRODUCTION_SUITE_RU.md).
- [Deterministic seed streams v1](DETERMINISTIC_SEED_STREAMS_V1.md) — independent random domains and per-file seed manifests.
- [Hip-Hop Preset Crate](../examples/hip-hop-presets/README.md) — four loadable beatmaking starters.
- [Architecture](ARCHITECTURE.md) — processing pipeline and data ownership.
- [Sound Truth Duties v1](SOUND_TRUTH_DUTIES_V1.md) — twenty named audio duties mapped to bounded C11 offline DSP APIs and a Reaper control contract.
- [NTSR / КНФ-20 scientific corpus review](https://github.com/Ivan-VHS/DAK/blob/main/docs/SCIENTIFIC_CORPUS_REVISION_STANDARD_V1.md) — provenance, terminology, measurement limits, reproducibility and controlled compaction for DSP, loudness, stochastic routing and genre-scoring claims (dependency: DAK #282).
- [Rhythmic Pattern Exploration v1](RHYTHMIC_PATTERN_EXPLORATION_V1.md) — proposed offline audio profile for repetition, grouping, pulse and duration.
- [Quantum Audio Engine](QUANTUM_AUDIO_ENGINE.md) — offline rendering behavior.
- [Ventu Audio Script v1](VENTU_AUDIO_SCRIPT_V1.md) — bounded .vas language compiled into transactional offline DSP chains.
- [MIDI and resampling](MIDI_AND_RESAMPLING.md) — import and conversion boundaries.
- [GENREFLOW MIDI interoperability v1](GENREFLOW_INTEROP_V1.md) — compiler-produced SMF format-1 golden source and bounded offline import test.
- [Plugin interfaces](PLUGINS.md) — offline DSP extension model.
- [Source integration](SOURCE_INTEGRATION.md) — asset provenance and licensing rules.
- [NEXUS audio profile](NEXUS_AUDIO_PROFILE_V1.md) — offline processing ownership and companion-tool integration.
- [Reaper neural audio contract v1](REAPER_NEURAL_AUDIO_CONTRACT_V1.md) — deterministic offline worker profiles; no callback execution or audio upload.
- [Reaper Backend Binding v1](REAPER_BACKEND_BINDING_V1.md) — offline DSP backend, preset ownership and real-time audio isolation requirements.

- [Reaper + Pytyliki migration inventory](REAPER_PYTYLIKI_MIGRATION.md) — musical/native ownership, source baseline and migration acceptance gates.

- [Pulse audio boundary v1](PULSE_AUDIO_BOUNDARY_V1.md) — fixed SPSC transport primitive, xrun taxonomy and separation from the offline renderer.
- [Browse by topic

- [Audio pipeline and DSP](clusters/audio-dsp.md) · [Studio, presets and plugin workflows](clusters/studio-workflows.md)
- [Architecture and runtime contracts](clusters/architecture-runtime.md) · [UI and visual system](clusters/ui-visual.md)
- [Quality and engineering evidence](clusters/quality-engineering.md) · [Integration, governance and planning](clusters/integration-governance.md)

## Shared standards

- [Unified documentation standard](UNIFIED_DOCUMENTATION_STANDARD.md)
- [Engineering baseline](ENGINEERING_BASELINE.md)
- [Contributing](../CONTRIBUTING.md) · [Security](../SECURITY.md)

Offline DSP, asset ownership, format limits and implemented behavior must be checked against source, schemas and tests. The index is navigation, not proof of implementation.

- [PROJECT LADDER](PROJECT_LADDER.md) — project evolution and maturity reference.

## Human continuity research

- [HC-CRG Offline Telemetry Sonification v1](HC_CRG_TELEMETRY_SONIFICATION_V1.md) — optional deterministic offline sonification of non-personal facility telemetry; not an alarm, diagnosis or equipment-control path.
