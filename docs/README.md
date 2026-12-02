# VentuSample documentation

The [root README](../README.md) is the public entry point for project purpose, current maturity, build requirements, quick start, screenshots and implementation boundaries. This index links to the deeper technical contracts.

## Key pages
- [NEXUS system-service boundaries](NEXUS_SYSTEM_SERVICE_BOUNDARIES_V1.md) — AudioSubsys ownership and offline-processing limits.

| Hub | Scope |
|---|---|
| [OCTA8.md](OCTA8.md) | OCTA-8 native C++20 typed-value contract and adapter |
| [FEATURES.md](FEATURES.md) | generator, pack, plugin and DSP capability matrix |
| [MIDI_AND_RESAMPLING.md](MIDI_AND_RESAMPLING.md) | bounded MIDI parser and offline sample-rate conversion |
| [OFFLINE_SPECTRUM_ANALYSIS.md](OFFLINE_SPECTRUM_ANALYSIS.md) | bounded C11 FFT and spectral descriptors |
| [PROGRAM_CATALOG_1000.md](PROGRAM_CATALOG_1000.md) | sound-project adoption map for the 1,000-item catalogue |
| [ARCHITECTURE.md](ARCHITECTURE.md) | audio pipeline, renderer and parameter boundaries |
| [RESILIENCE_POLICY.md](RESILIENCE_POLICY.md) | offline trust, bounded recovery policy and contract-only maturity |
| [PLUGINS.md](PLUGINS.md) | built-in tools, C++20 plugin SDK, metadata-only manifest discovery and lifecycle |
| [QUANTUM_AUDIO_ENGINE.md](QUANTUM_AUDIO_ENGINE.md) | 133 DSP module catalogue, 21 reusable kernels and offline WAV contract |
| [USER_GUIDE_RU.md](USER_GUIDE_RU.md) | operation, profile selection and Russian UI labels |
| [QUALITY_MONOLITH_RHYTHM.md](QUALITY_MONOLITH_RHYTHM.md) | 20×3 quality/cohesion/rhythm acceptance matrix |
| [SOURCE_INTEGRATION.md](SOURCE_INTEGRATION.md) | WAV constraints and source-rights requirements |
| [REAPER_PACK_AUDIT.md](REAPER_PACK_AUDIT.md) | manifest-only interoperability with Reaper |
| [UI_MOTION.md](UI_MOTION.md) | persisted Qt motion preferences, project-BPM indicator and accessibility limits |
| [ANATIDAE_DESKTOP_DESIGN_SYSTEM.md](ANATIDAE_DESKTOP_DESIGN_SYSTEM.md) | visual tokens and workbench UX |
| [MORA_AMBER_DESIGN_SYSTEM.md](MORA_AMBER_DESIGN_SYSTEM.md) | default amber profile and native theme integration |
| [PROJECT_STEWARDSHIP_STANDARD.md](PROJECT_STEWARDSHIP_STANDARD.md) | release, privacy and communication rules |
| [schemas/ventusample.pack.v1.schema.json](../schemas/ventusample.pack.v1.schema.json) | pack schema v1 |
| [schemas/ventusample.pack.v2.schema.json](../schemas/ventusample.pack.v2.schema.json) | tonal metadata schema v2 |
| [../schemas/ivan-vhs.plugin.v1.schema.json](../schemas/ivan-vhs.plugin.v1.schema.json) | shared plugin manifest schema |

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

The normative [Unified Documentation Standard](UNIFIED_DOCUMENTATION_STANDARD.md) defines maturity labels, evidence rules, terminology, localization and documentation acceptance criteria. The repository-specific implementation and tests remain authoritative for product behavior.

## Repository map

~~~text
src/                       C++20 generator, DSP integration and optional Qt desktop
src/compat/pytyliki-dsp/   C11 DSP support library
tests/                     generator, DSP, preset and contract tests
schemas/                   versioned pack, preset and plugin schemas
docs/clusters/             focused architecture and workflow hubs
assets/readme/             editable SVG visual assets
assets/screenshots/        real desktop captures
.github/workflows/         CI, native build and desktop capture
~~~

## Evidence and scope

Source code, tests and schemas define what the application currently does. A catalogue entry or manifest digest is not evidence of audio ownership, plugin trust or runtime availability. Plugin discovery remains metadata-only, generated/imported audio rights remain the operator's responsibility, and DSP processing is offline.
