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

## Local signal integration

- [CHRONO-SYNAPSE audio boundary v1](CHRONO_SYNAPSE_AUDIO_BOUNDARY_V1.md) — prepared graph sonification boundary, real-time callback constraints and the DAK haptics ownership split.

## Project quality and identity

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
