# VentuSample Audio Workstream Specification — V7–V14

**Status:** subordinate product-technical specification; portfolio priority and execution order are governed exclusively by [SOVEREIGN-ROADMAP.md](SOVEREIGN-ROADMAP.md)  
**Recorded:** 2026-12-30 · **Canonical portfolio task owner:** VentuSample  
**Owner:** VentuSample  
**Primary execution boundary:** native C++20/C11, deterministic local/offline audio

## Reading this specification correctly

The retained conversation summary confirms that a detailed VentuSample second-wave roadmap labelled V7–V14 was discussed. The exact original stage titles and full acceptance text are not present in the accessible summary. The eight stages below therefore **normalize the recoverable product requirements into an evidence-based closure roadmap**. They are not represented as verbatim historical wording or as proof that every stage is new work.

The repository already contains substantial implementations. Each stage separates the current baseline from remaining closure work so that existing code is reused rather than duplicated.

## V7 — CRATE, sample intelligence and MPC workflow

**Product outcome:** turn source digging, sample inspection, chopping and rhythmic re-ordering into one repeatable, non-destructive workflow.

**Existing baseline**
- CRATE Sample Intelligence Workbench in the portable C++20 core and optional Qt desktop UI.
- PCM16, PCM24 and IEEE Float32 source reading within the documented resource bounds.
- Crate Scout peak/RMS/crest, opening-energy, band-energy and stereo-correlation diagnostics.
- Transient, Grid, Micro and Asymmetric chop-map modes, bounded slice adjustment and chop re-ordering.
- MPC-oriented lane timing for kick, snare, hats, percussion and sample chops.
- Semitone repitching, cut-on-next behavior and bounded attack/release ramps.

**Closure work**
- Build a rights-cleared golden corpus covering drums, soul-like phrases, orchestral fragments, mono/stereo sources and difficult transient cases.
- Measure false-positive and missed-onset behavior before changing transient defaults.
- Keep source inspection, musical interpretation and rights/provenance as separate facts.
- Connect saved chop maps to Creative Session and pack manifests without changing the legacy four-slice generator contract.

**Acceptance evidence**
- Deterministic chop maps for fixed source digest and settings.
- Boundary tests for minimum/maximum frames, slice counts and malformed PCM.
- Source digest preserved; imported source remains unchanged.
- The old generator/preset output remains compatible.

**Current status:** core workbench is implemented; broader corpus calibration and persistence integration remain follow-up work.

## V8 — Procedural synthesis and instrument material

**Product outcome:** create original tonal, percussive and textural material from bounded, reusable native primitives.

**Existing baseline**
- C++20 procedural synthesis primitives with caller-owned audio blocks.
- Seeded waveform oscillator, PolyBLEP saw/square behavior, ADSR lifecycle and bounded kick synthesis.
- Existing procedural instrument and CINEFORGE synthesis paths.

**Closure work**
- Expand reusable primitives only where existing catalogue and instrument code cannot be composed.
- Add golden vectors for waveform shape, envelope transitions, frequency limits and seeded output.
- Measure allocation behavior and offline throughput on supported toolchains.
- Define a consistent instrument preset contract that can be consumed by generator and pack workflows.

**Acceptance evidence**
- Deterministic golden-vector tests with named tolerances.
- Invalid ranges, zero-length stages, frame bounds and non-finite values fail closed.
- Allocation and performance claims are backed by repeatable measurements.
- No existing pack renderer changes without an explicit compatibility test.

**Current status:** a narrow synthesis foundation is implemented; broader instrument breadth and benchmark evidence remain open.

## V9 — Cohesive Pack Foundry and CINEFORGE

**Product outcome:** export complete, internally consistent creative crates rather than disconnected WAV files.

**Existing baseline**
- Creative Pack Foundry with Parameters, Random and Reference modes.
- Music, separately rendered Drums/Bass/Melody stems, MIDI, one-shots and domain-specific CINEFORGE assets.
- CINEFORGE procedural families with Dry, Wet, Attack, Body and Tail exports.
- Versioned manifests, deterministic seeds and refusal to overwrite existing pack directories.

**Closure work**
- Make pack manifests the stable join point for all exported artefacts, render evidence and source references.
- Add a pack-level consistency check for missing, duplicate, malformed or unreferenced files.
- Preserve the distinction between independent target stems, synthesis layers and true source separation.
- Add a human review checklist for mood, naming, loudness, variation contrast and pack cohesion.

**Acceptance evidence**
- A fixed seed produces repeatable pack output within the supported implementation.
- Every manifest reference resolves to an exported file with validated format and metadata.
- Existing destinations remain untouched.
- Pack quality review records measured facts separately from creative judgement.

**Current status:** core pack and CINEFORGE export paths are implemented; a unified pack-level evidence and review layer is the main follow-up.

## V10 — Generation intelligence and sound-quality direction

**Product outcome:** make generation decisions measurable and reviewable, while keeping the producer in control.

**Existing baseline**
- Read-only Sample Quality Gate.
- Offline render metrics for sample peak, estimated true peak, RMS, crest factor, DC offset, clipping fraction, phase correlation and spectral balance.
- Reaper-side quality decisions and bounded recommendations.
- Explicit owner approval before applying a recommendation to a subsequent render.

**Closure work**
- Calibrate thresholds against named reference sets and delivery targets instead of treating one profile as universal.
- Retain diagnostic reason codes and measurement provenance in render reports.
- Add listening review and genre-specific reference evaluation without collapsing them into one opaque score.
- Only consider a local model adapter after its weights, version, dataset, repeatability and resource limits are specified.

**Acceptance evidence**
- Silence, clipped, phase-inverted, short one-shot, malformed and non-finite fixtures are covered.
- Every recommendation is bounded, explainable and non-mutating until approved.
- No remote audio upload or audio-callback inference is introduced by default.
- Technical PASS is never labelled as an artistic-quality guarantee.

**Current status:** technical gate and recommendation contracts exist; perceptual calibration and production model inference are not established by those contracts.

## V11 — Creative Session, project intent and provenance

**Product outcome:** retain enough context to reproduce, audit and continue a creative session.

**Existing baseline**
- Versioned Creative Session model with canonical deterministic JSON.
- Session identity, seed, preset identity/version, timing/format parameters, source digests/licence labels and ordered user-visible events.
- Capacity and input validation for source references, events, timing and identifiers.

**Closure work**
- Capture generator and Workbench operations at the actual UI action boundary.
- Link session identity to the produced pack manifest and render evidence.
- Add explicit autosave, crash recovery and user-visible session browsing.
- Define source relocation behavior and recovery messages without silently rewriting user paths or losing provenance.

**Acceptance evidence**
- Same logical session serializes to the same canonical JSON.
- Every captured event has a stable sequence and valid bounded payload.
- Session-to-pack linkage identifies the render that actually completed.
- Recovery tests cover interrupted writes and incompatible schema versions.

**Current status:** data model and serializer are implemented; UI capture, autosave/recovery and session-to-pack integration remain open.

## V12 — Offline Session Studio and arrangement workflow

**Product outcome:** make VentuSample's multitrack workflow reliable for composing, editing and printing offline projects.

**Existing baseline**
- Bounded audio/MIDI track and clip models.
- Non-destructive WAV clip references, source ranges, timeline placement, gain and fades.
- MIDI note events, timeline selection, sixteenth-note movement, undo/redo snapshots and track controls.
- Built-in offline insert chains and gain automation.
- Versioned .ventudaw save/load with structural validation and atomic file replacement.
- PCM16, PCM24 and IEEE Float32 offline render, MIDI type 1 export and render reports.

**Closure work**
- Complete the desktop tempo-map and meter-map editor.
- Add waveform view, clip drag/trim/fade handles, snap/grid, loop and punch controls.
- Improve piano-roll interaction while preserving the existing MIDI model.
- Provide a portable project-asset workflow so a project can be moved without breaking referenced source paths.
- Keep real-time input/output, live recording and hard-real-time guarantees as a separately scoped subsystem.

**Acceptance evidence**
- Save/load round-trip preserves the project graph and stable IDs.
- Offline renders remain deterministic for identical source files and project state.
- MIDI export round-trips tempo, meter and note events.
- Project relocation reports missing assets explicitly and never substitutes a different source silently.

**Current status:** offline engine and core UI are documented as implemented; advanced editing, portable asset collection and live transport remain separate gaps.

## V13 — Processing language, plug-in boundaries and Reaper federation

**Product outcome:** unify the built-in processing catalogue and ecosystem orchestration without duplicating audio execution ownership.

**Existing baseline**
- Ventu Audio Script (.vas), a bounded declarative offline-chain language.
- Explicit namespaces for Quantum, Audio Suite and Humanizer engines.
- Shared processor catalogue and existing native tests.
- Reaper backend binding for typed request validation, policy and orchestration.
- Optional VST3 audio-effect host path when the official local SDK is available.

**Closure work**
- Keep VAS parsing, validation and execution contracts aligned with the live native catalogue.
- Make catalogued, partial and executable modules visibly distinct.
- Add missing VST3 host maturity only through separate verified slices: state persistence, editor lifecycle, latency reporting/compensation, crash containment and advanced routing.
- Keep any future real-time path on a separately reviewed callback-safe architecture.
- Keep generic orchestration in Reaper; keep audio buffers, DSP and renders in VentuSample.

**Acceptance evidence**
- Script compile errors have stable diagnostics and bounded inputs.
- Every executable module resolves to a real native implementation and tested parameter contract.
- Reaper requests cannot bypass local validation or mutate audio outside VentuSample's render path.
- Unavailable SDKs and unsupported plug-in capabilities fail visibly without breaking the native core build.

**Current status:** VAS and Reaper contracts are present; advanced VST3 hosting and real-time guarantees remain unclaimed.

## V14 — Native experience, release readiness and repository conformance

**Product outcome:** deliver the complete workstation as a coherent, accessible, maintainable native product.

**Existing baseline**
- Shared MORA visual system and VentuSample Lobster Noir option.
- Theme-aware native Qt workstation surfaces and material components.
- Repository architecture contracts, native test suite, documentation and release workflows.
- Existing README describes supported build and test entry points and records explicit DAW limits.

**Closure work**
- Reconcile every design concept with the actual Qt surface; remove stale or duplicate UI paths rather than adding parallel shells.
- Keep the product's rich, material, tactile visual language while preserving measured waveform/spectrum fidelity, keyboard access, focus visibility and reduced-motion behavior.
- Verify clean Windows and Linux builds, Qt availability branches, optional .NET behavior and release packaging on the exact candidate revision.
- Make every roadmap requirement trace to source, test and CI evidence; keep planned, partial and verified states separate.
- Audit the portfolio boundary so first-party audio modules live in VentuSample and other repositories use only approved adapters or exported artefacts.

**Acceptance evidence**
- Clean release build and focused/full CTest results on named supported environments.
- UI smoke and accessibility evidence for key workflows.
- Documentation links, manifests, schemas and test registration validate in CI.
- Release artifacts are reproducible and carry the documented integrity/provenance evidence.
- The architecture and implementation inventories agree.

**Current status:** strong design and governance foundations exist; cross-platform release proof and complete UX closure must be recorded per release rather than inferred from documentation.

## Cross-stage invariants

Every stage must preserve:

1. VentuSample remains the only first-party owner of audio DSP, sample generation, synthesis, rendering and pack creation.
2. Imported sources are read-only; exports use new destinations.
3. Deterministic seeds and canonical manifests remain stable compatibility points.
4. Rights and licences are user-supplied facts, not inferred labels.
5. Advice never silently mutates a render; a producer approves the next render.
6. Technical analysis does not claim artistic certainty.
7. New components must compose with current code and contracts; duplicate subsystems require a documented reason.
8. Requirements are only marked verified after an executed test or CI result for the exact revision.

## Evidence references

- [Historical product canon](VENTUSAMPLE_HISTORY_AND_PRODUCT_CANON_V1.md)
- [CRATE Sample Intelligence & MPC Workbench](SAMPLE_INTELLIGENCE_MPC_WORKBENCH.md)
- [Creative Reference and Sound Pack Foundry](CREATIVE_REFERENCE_SOUNDPACKS_V1.md)
- [CINEFORGE](CINEFORGE.md)
- [Procedural synthesis NEXT-10](engineering/next10/ventusample-procedural-synthesis-core-2026-12-21.md)
- [Sample Quality Gate](SAMPLE_QUALITY_GATE.md)
- [Generation Intelligence and Quality Loop](GENERATION_INTELLIGENCE_AND_QUALITY_LOOP_V1.md)
- [Creative Session](VENTUSAMPLE_CREATIVE_SESSION_V1.md)
- [Ventu Session Studio](VENTU_DAW_STUDIO_V1.md)
- [Ventu Audio Script](VENTU_AUDIO_SCRIPT_V1.md)
- [Reaper Backend Binding](REAPER_BACKEND_BINDING_V1.md)
- [Visual System 2027](uiux/VENTUSAMPLE_VISUAL_SYSTEM_2027.md)
