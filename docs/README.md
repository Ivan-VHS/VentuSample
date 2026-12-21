# VentuSample documentation

The root [README](../README.md) is the product entry point for the deterministic offline-rendering workflow, supported formats, build commands and execution boundaries. The [VentuSample Studio screenshot](../assets/screenshots/ventusample-studio.png) is a captured application view; the workflow graphic is supplemental and does not imply real-time playback.

## Start here

- [Feature matrix](FEATURES.md) — generator, offline DSP, pack formats and desktop maturity.
- [Architecture](ARCHITECTURE.md) — ownership and signal/data flow.
- [CRATE Production Suite](CRATE_PRODUCTION_SUITE.md) — sample selection, chopping, groove, texture and export workflow.
- [Hip-Hop Preset Crate](../examples/hip-hop-presets/README.md) — deterministic starting presets.
- [Creative Session v1](VENTUSAMPLE_CREATIVE_SESSION_V1.md) — native session record and canonical serializer; automatic generator/UI persistence is not yet connected.

## Audio engine and formats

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

VentuSample is an offline renderer, not a DAW or real-time audio host. A creative-session schema/serializer does not imply automatic session capture or UI persistence. A plugin manifest or discovered metadata does not authorize automatic DLL/SO loading. Validate every feature claim against source, schemas, tests and output-format contracts.
