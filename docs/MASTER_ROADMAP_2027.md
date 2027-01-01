# VentuSample — Unified Master Roadmap 2027

**Document ID:** VENTUSAMPLE-MASTER-ROADMAP/2.0.0  
**Role:** Exclusive portfolio owner of audio creation, sample intelligence, synthesis, DSP, multitrack audio projects, mixing and audio output.

## 0. Authority and invariants

This is the single combined VentuSample roadmap. All audio-domain implementation stays here: sample generation, sound design, slicing/chopping, synthesis, stems, DSP, effects, mastering, audio sessions, mixing, plugins and audio-device output. Other repositories may declare typed audio events or consume rendered artifacts, but must not duplicate DSP or audio production engines.

Reaper owns creative intent and deterministic policy/orchestration; DIND owns video/animation production and render-job planning; Noi owns media playback/visual review; HYR/Potreby/game projects emit audio-event intent; DAK offers authorized system/audio endpoints; Pytyliki provides low-level native primitives only where a specific ABI boundary is justified.

Imported source assets are immutable. Export uses new destinations. Seeds, source order, slicing, parameters and variation IDs are explicit. Rights/licensing are user-supplied provenance facts, never inferred. Advice must not silently mutate a render. Technical metrics do not claim artistic certainty. A planned VST/real-time path is not a qualified host/driver.

## 1. Product architecture and circles

The six-circle ownership model is a domain/dependency model, not a required folder structure:

| Circle | Responsibility | Boundary |
|---|---|---|
| 0 Abyss Core | Bounded audio buffers and reusable C11/C++20 DSP primitives | No Qt, filesystem workflow, device or OS service dependency |
| 1 Ritual I/O | WAV/pack import-export and peer adapters | Validate untrusted input; no background network transport |
| 2 Covenant Configuration | Typed parameters, profiles, presets, seeds and creative sessions | Explicit versioned state and deterministic defaults |
| 3 Pulse DSP | Seeded generation, offline routing, effects and mastering | Bounded buffers; real-time guarantees need separate qualification |
| 4 Iron Probe | Signal evidence, diagnostics, quality and telemetry | Measurement reports results; never silently changes samples |
| 5 Flow Weave | Qt desktop, DAW transport and Qt Multimedia adapter | User-started device I/O; consumes portable graph contracts |

Build structure currently describes C++20 core, C11 compatibility DSP, Qt6 Widgets/Multimedia desktop and optional VST3 host when the official local SDK is available. Keep portable DSP libraries free of Qt and OS device dependencies. The DAW graph/transport, seeded stochastic router, audio evidence and optional Reaper bridge have explicit module boundaries. The Reaper bridge is optional and may not become a second audio renderer.

## 2. V7–V14 second-wave closure roadmap

The V7–V14 labels are a reconstructed roadmap map from recoverable requirements and current source. They are not a verbatim restoration of an undocumented historic stage description, and they do not mean each stage is entirely unimplemented.

### V7 — CRATE, sample intelligence and MPC workflow
Existing baseline: portable C++20 CRATE workbench/optional Qt UI; PCM16/PCM24/Float32 reads; peak/RMS/crest/opening-energy/band-energy/stereo-correlation diagnostics; transient/grid/micro/asymmetric chop maps; bounded slice adjustment/reorder; MPC lane timing; semitone repitch; cut-on-next and bounded attack/release ramps.
Closure: rights-cleared golden corpus (drums, soul-like/orchestral source, mono/stereo, difficult transients); measured false-positive/missed-onset calibration; source digest and rights facts separated from interpretation; persist chop maps into Creative Session and pack manifests without breaking legacy four-slice output.
Gate: fixed digest+settings produce deterministic chop maps; malformed PCM and min/max frame/slice bounds reject; source remains unchanged; old output compatibility tests pass.

### V8 — Procedural synthesis and instrument material
Existing baseline: caller-owned audio blocks, seeded oscillators, PolyBLEP saw/square, ADSR lifecycle, bounded kick synthesis, instrument and CINEFORGE synthesis paths.
Closure: expand only reusable primitives that cannot be composed from existing code; golden vectors for waveform/envelope/frequency/seed; allocation and offline throughput measurements; common instrument preset contract.
Gate: deterministic named-tolerance vectors; invalid/non-finite/zero-length and frame-boundary cases fail closed; measured performance; legacy renderer compatibility.

### V9 — Cohesive Pack Foundry and CINEFORGE
Existing baseline: Creative Pack Foundry with Parameters/Random/Reference modes; music, drums/bass/melody stems, MIDI, one-shots, CINEFORGE dry/wet/attack/body/tail assets, versioned manifests, deterministic seeds and refuse-overwrite behavior.
Closure: pack manifest becomes the stable join point for exports, render evidence and source references; pack-level missing/duplicate/malformed/unreferenced file validation; distinguish independent target stems from synthesis layers and true source separation; human review of mood, naming, loudness, variation and cohesion.
Gate: same seed reproduces output; every manifest path resolves with validated format/metadata; existing destination is not overwritten; source separation claims reflect actual algorithm.

### V10 — Generation intelligence and sound-quality direction
Existing baseline: bounded quality analysis, generation profiles and repeatable parameter surfaces.
Closure: reference corpus, quality measures, variation diversity, transient/pitch/tonality and spectral checks; recommendation remains advisory; producer approves regeneration.
Gate: golden fixtures with source/renderer/settings provenance, false-positive review, no automatic sample mutation and no universal artistic-quality claim.

### V11 — Creative Session, project intent and provenance
Existing baseline: session data model, serializer, generation/variation/seed history and source identities.
Closure: canonical JSON/session representation, event timeline, crash recovery, user-visible session browse, source relocation and pack linkage.
Gate: same logical session serializes identically; stable event sequence; each pack links to the actual completed render; interrupted writes and schema incompatibility recover safely.

### V12 — Offline Session Studio and arrangement workflow
Existing baseline: bounded audio/MIDI tracks and clips; non-destructive WAV source references, source ranges, timeline position, gain/fades, takes/comping, MIDI note events, selection, sixteenth-note move, undo/redo snapshots, insert chains and automation; .ventudaw persistence; PCM16/PCM24/Float32 offline render and MIDI type 1 export.
Closure: tempo/meter map editor, waveform view, clip drag/trim/fade, snap/grid, loop/punch, piano roll, portable project-asset collection and missing-source reports. Live transport/recording/hard real-time guarantees remain a separately scoped capability.
Gate: project graph and stable IDs round-trip; identical project/source gives deterministic offline render; MIDI tempo/meter/note export round-trips; relocation never silently substitutes missing source.

### V13 — VAS, plug-in boundaries and Reaper federation
Existing baseline: bounded declarative Ventu Audio Script (.vas), Quantum/Audio Suite/Humanizer namespaces, shared processor catalogue, native tests, typed Reaper backend binding and optional VST3 host when official SDK exists.
Closure: align parser/validator/executor with actual native catalogue; visually distinguish catalogued/partial/executable modules; advance VST3 hosting only through state persistence, editor lifecycle, latency reporting/compensation, crash containment and routing; keep any real-time callback-safe path separate.
Gate: stable diagnostics, bounded script input, every executable module maps to native implementation and tested parameters, Reaper requests cannot bypass local validation, missing SDK fails visibly without breaking portable core.

### V14 — Native experience and release
Existing baseline: shared MORA visual system, Lobster Noir theme, Qt native surfaces, tests/docs/release workflows.
Closure: reconcile design concepts with actual Qt surfaces; preserve waveform/spectrum fidelity, keyboard access, focus, reduced motion and accessibility; clean Windows/Linux builds; Qt availability and optional VST3/.NET behavior; exact-head documentation/schema/test registration.
Gate: named Windows/Linux release builds, focused/full CTest, GUI/accessibility smoke, reproducible package and provenance/integrity evidence. No release from roadmap text.

## 3. Core architecture and format contracts

- Preserve DAW .ventu session format v1 with little-endian versioned header, declared payload, embedded float PCM assets, tracks, routing, sends, takes, comp regions and ordered automation. File/asset/frame bounds, complete-candidate validation and atomic sibling replacement prevent partial mutation. FNV-1a is corruption detection, not cryptographic signature.
- Keep pack manifest versions explicit; each source, parameter, seed, stem, preset, MIDI and exported file has stable identity and provenance.
- Keep import/export parsers bounded by file, frame, channel, track, clip, nesting and decompression limits.
- Audio graph execution declares sample rate, channel count, buffer ownership, format, latency and resource budgets. Real-time callback guarantees require lock/allocation/wait testing, not just successful offline render.
- Optional plug-in host and Reaper bridge fail visibly when SDK, compiler, runtime or ABI is unavailable.

## 4. Automation workstreams

The local Automation Roadmap contains 20 workstreams: plan governance; triggers; synchronization; prioritization; project config; toolchain; branch sync; integration; quality flow; diagnostics; tests; scale validation; verification; host deployment/distribution; test matrix; recovery; controls; observability; documentation; release publication. Each row retains its local evidence paths and state active/extend/planned. Distribution of desktop artifacts is distinct from deployment of a hosted service. Do not silently weaken checks or publish without approval.

## 5. Portfolio architecture corrections

- VentuSample exclusively owns audio creation, DSP, mix, sound design, mastering, audio-device output and audio plugin integration.
- Pytyliki's old audio-analysis module is retired; it must not reappear in Pytyliki core.
- HYR and Potreby consume event/intent contracts; they do not own duplicate DSP or audio mixers.
- DIND owns video/animation project and render-job orchestration; Noi owns playback/review; neither creates a competing audio engine.
- Reaper owns typed policy and creative job planning; local VentuSample validation and native execution remain authoritative.
- Older architecture includes a standalone budget planner CMake target. Monetary/day-budget calculations do not belong in the creative audio workflow; reconcile this legacy target/documentation and remove budget dashboards from product surfaces rather than expanding it.

## 6. Quality and release programme

Native correctness: strict C/C++ warnings, CTest, ASan/UBSan, fuzz parsers and pack loaders, allocation-failure, malformed PCM, clipping, non-finite values, overflow, race/queue and callback-safety tests.

Audio quality: peak/true-peak/clipping, silence, transient/onset, frequency response, stereo correlation, sample-rate conversion, passband/anti-alias, channel separation and golden renders with tolerances.

Reproducibility: pinned toolchain and compiler flags, seed, source digest, profile/parameters, source order, plugin versions and rendered artifact digest.

Release: clean Windows/Linux build; optional Qt/VST3 lanes; test matrix; license/source attribution; package manifest; clean-machine installation; rollback/recovery and actual release artifact receipt.

## 7. Source register

- docs/VENTUSAMPLE_V7_V14_ROADMAP_V1.md — detailed second-wave V7–V14 requirements and current implementation boundaries.
- docs/ARCHITECTURE.md and ADR-0003 — six-circle ownership, C11/C++20/Qt targets and dependency rules.
- docs/DAW_PROJECT_FORMAT_V1.md — portable offline multitrack format and validation/atomic persistence.
- docs/OFFLINE_MULTITRACK_PROJECTS_V1.md — offline arrangement/workflow.
- docs/AUTOMATION_ROADMAP.md — 20 automation workstreams.
- docs/SAMPLE_INTELLIGENCE_MPC_WORKBENCH.md — CRATE and chopping workflow.
- docs/CREATIVE_REFERENCE_SOUNDPACKS_V1.md and docs/CINEFORGE.md — pack foundry and CINEFORGE.
- docs/SAMPLE_QUALITY_GATE.md and docs/GENERATION_INTELLIGENCE_AND_QUALITY_LOOP_V1.md — quality and generation evidence.
- docs/VENTUSAMPLE_CREATIVE_SESSION_V1.md — session identity, events and provenance.
- docs/VENTU_DAW_STUDIO_V1.md — offline session studio and DAW workflow.
- docs/VENTU_AUDIO_SCRIPT_V1.md — bounded VAS language.
- docs/REAPER_BACKEND_BINDING_V1.md — optional typed policy adapter.
- docs/uiux/VENTUSAMPLE_VISUAL_SYSTEM_2027.md and README.md — visual and product guide.
- docs/PORTFOLIO_ROADMAP_2027.md — prior portfolio summary, now compatibility index.

## 8. Maintenance

Every roadmap row needs owner, stable ID, implementation path, dependency, target, test and status. Preserve native path until parity is measured. A plugin catalogue entry or sample pack manifest is not an executable plugin or produced audio. Promote to verified only on exact SHA, named environment, test run, and output digest.

## 11. Complete legacy planning-source inventory

The following source paths were present in this repository tree when this master was rebuilt. Their requirements, decisions, lists, acceptance constraints and historical context are integrated in the master sections above. The files remain available as subordinate technical sources and provenance; their original status words are not implementation evidence. When a source changes, reconcile both the affected master requirement and this inventory.

- docs/APPROVAL_BUDGET_LANGUAGE_POLICY_V1.md
- docs/ARCHITECTURE.md
- docs/ARCHITECTURE_2.md
- docs/AUDIO_RENDER_QUALITY_V2.md
- docs/AUDIO_RENDER_QUALITY_V2_RU.md
- docs/AUDIO_RENDER_QUALITY_V2_UK.md
- docs/AUDIO_RENDER_QUALITY_V2_ZH.md
- docs/AUTOMATION_ROADMAP.md
- docs/AUTONOMOUS_REPOSITORY_TO_RELEASE_ADOPTION.md
- docs/CREATIVE_QUALITY_ENGINE_V1.md
- docs/DAK_DESIGN_CANON.md
- docs/DAK_SOVEREIGN_CANON.md
- docs/DAW_PROJECT_FORMAT_V1.md
- docs/ENGINEERING_GOVERNANCE_V1.md
- docs/EVOLUTION_ATLAS_2026-12-13.md
- docs/FULL_BEAT_COMPOSITION_CONTRACT_V1.md
- docs/GENERATION_INTELLIGENCE_AND_QUALITY_LOOP_V1.md
- docs/GENERATION_QUALITY_ADVISOR_V1.md
- docs/GENERATION_QUALITY_ASSISTANT_INTEGRATION_V1.md
- docs/GENRE_CONTRACTS.md
- docs/GRAPHIC_RUNTIME_GAP_IMPLEMENTATION.md
- docs/INDUSTRY_RELEASE_ASSURANCE_2026.md
- docs/INFORMATION_ARCHITECTURE.md
- docs/IVAN_VHS_SYSTEM_ARCHITECTURE_V1.md
- docs/IVHS_RELEASE_CONTRACT_V1.md
- docs/LANGUAGE_FEDERATION_V1.md
- docs/LANGUAGE_QUALITY.md
- docs/MATHEMATICAL_FORMALIZATION_ATLAS.md
- docs/MAXIMUM_STUDIO_QUALITY_V1.md
- docs/MUSIC_STYLE_ATLAS_V1.md
- docs/NATIVE_LANGUAGE_SUPPORT_V1.md
- docs/NEURAL_SYSTEM_CONTRACT.md
- docs/OFFLINE_MULTITRACK_PROJECTS_V1.md
- docs/POLYGLOT_FABRIC.md
- docs/PRODUCT_RELEASE_TARGET.md
- docs/PROJECT_ATLAS.md
- docs/PROJECT_HIERARCHY_AND_REFERENCE_MODEL.md
- docs/PROJECT_LADDER.md
- docs/PROJECT_QUALITY_V1.md
- docs/PROJECT_STEWARDSHIP_STANDARD.md
- docs/QUALITY_AND_CLARITY_ASSURANCE.md
- docs/QUALITY_COMMERCIAL_STANDARD.md
- docs/QUALITY_MONOLITH_RHYTHM.md
- docs/QUALITY_REMEDIATION_STANDARD.md
- docs/QUALITY_REPEATABILITY_NATIVE.md
- docs/REAPER_FIRST_ARCHITECTURE_V1.md
- docs/REAPER_LANGUAGE_INTEGRATION.md
- docs/REAPER_NEURAL_AUDIO_CONTRACT_V1.md
- docs/RECIPROCAL_REPOSITORY_LANGUAGE_EVOLUTION_V1.md
- docs/RELEASE.md
- docs/RELEASE_ROADMAP_AI.md
- docs/RELEASE_TRUST.md
- docs/RELEASE_TRUST_2.md
- docs/REORG_PLAN.md
- docs/REPOSITORY_REORGANIZATION_PLAN.md
- docs/REPOSITORY_TREE_IMPLEMENTATION_GUIDE_RU.md
- docs/ROADMAP_GOVERNANCE_CI_SCALE.md
- docs/SAMPLE_INTELLIGENCE_MPC_WORKBENCH.md
- docs/SAMPLE_INTELLIGENCE_MPC_WORKBENCH_RU.md
- docs/SAMPLE_QUALITY_GATE.md
- docs/SEEDED_RANDOM_CONTRACT_V1.md
- docs/SIGNAL_QUALITY_AND_ECOSYSTEM_INTEGRATION_V1.md
- docs/SONIC_LANGUAGE_V1.md
- docs/SOVEREIGN_BEAT_77_IMPLEMENTATION_V1.md
- docs/STUDIO_DSP_QUALITY_V1.md
- docs/STUDIO_PRODUCTION_QUALITY_FABRIC_V1.md
- docs/SYSTEM_CAPABILITY_PROFILE.md
- docs/UI_UX_ATLAS_2026.md
- docs/VAS_LANGUAGE_EVOLUTION_V1.md
- docs/VENTUSAMPLE_HISTORY_AND_PRODUCT_CANON_V1.md
- docs/VENTUSAMPLE_HISTORY_CATALOG_V1.json
- docs/VENTUSAMPLE_HISTORY_CATALOG_V1.schema.json
- docs/VENTUSAMPLE_V7_V14_ROADMAP_V1.md
- docs/VENTU_DAK_AUDIO_GRAPH_LANGUAGE_V1.md
- docs/VENTU_QUALITY_DIRECTOR_V1.md
- docs/VISUAL_HELP_ATLAS.md
- docs/adr/0003-domain-adapted-six-circle-architecture.md
- docs/adr/0004-user-authorized-intent-pact-architecture.md
- docs/adr/0007-high-quality-source-resampling-and-wav-exports.md
- docs/architecture/CORE_FUNCTION_ARCHITECTURE.md
- docs/clusters/architecture-runtime.md
- docs/clusters/integration-governance.md
- docs/clusters/quality-engineering.md
- docs/design-system/VISUAL_QUALITY_STANDARD_V2.md
- docs/design-system/ivan-vhs-project-profile.v1.json
- docs/engineering/CHANGE_PLAN_IMPLEMENTATION_V1.md
- docs/engineering/next10/native-language-support-v1.md
- docs/engineering/next10/sample-intelligence-mpc-workbench.md
- docs/engineering/next10/studio-dsp-quality-export-2026-12-21.md
- docs/engineering/next10/veloradesk-file-workbench-v1.md
- docs/engineering/next10/ventu-intent-pact-architecture-2026-12-05.md
- docs/engineering/next10/ventu-sample-quality-gate.md
- docs/engineering/next10/ventu-six-circle-architecture-2026-12-05.md
- docs/engineering/next10/vhs-language-stack-v1.md
- docs/handbook/ARCHITECTURE_MAP.md
- docs/handbook/QUALITY_AND_COMPLETION.md
- docs/integrations/COCKOS_PROJECT_DESK_V1.md
- docs/markdown-implementation-index-2026-12-30.json
- docs/nextgen-rollout-2026-12-19/nextgen/CROSS_REPOSITORY_CONTRACTS.md
- docs/nextgen-rollout-2026-12-19/nextgen/ROADMAP.md
- docs/nextgen-rollout-2026-12-19/tests/test_ecosystem_contracts.rpr
- docs/nextgen-rollout-2026-12-19/tools/verify_ecosystem_contracts.rpr
- docs/project-atlas/atlas.json
- docs/superpowers/plans/2026-12-25-production-signal-quality.md
- docs/superpowers/plans/2026-12-25-sonic-quality-foundation.md
- docs/superpowers/plans/2026-12-25-ventu-audio-intelligence-v1.md
- docs/superpowers/plans/2026-12-31-music-style-catalog-plan.md
- docs/superpowers/plans/2026-12-31-ventu-vnt-front-end-v1.md
- docs/visual-atlas/IDENTITY.md
