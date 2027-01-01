# VentuSample — Historical Work Archive & Product Canon v1

**Status:** consolidated repository record  
**Recorded:** 2026-12-30  
**Product owner:** VentuSample  
**Execution model:** native, deterministic, local-first audio production

## Why this record exists

This document consolidates the VentuSample product direction retained in the accessible project history with the capabilities and boundaries already documented in this repository. It is a navigation and continuity layer, not a replacement for module specifications.

The accessible conversation summary preserves the major product themes and the existence of a detailed V7–V14 second-wave roadmap, but not the verbatim text of every earlier exchange or the exact original titles of all eight versions. The accompanying roadmap therefore labels its V7–V14 grouping as a **reconstructed planning map**, based on the surviving requirements, current source tree, module specifications and documented gaps. It does not present reconstructed wording as a verbatim historical transcript.

## 1. Product identity

VentuSample began as a native hip-hop sample generator and grew into a broader music-production workstation. Its product centre is still the creation and manipulation of original samples, chops, loops, instruments, stems and coherent sound packs. The workstation extends that centre with offline synthesis, arrangement, mixing, analysis, sound design and delivery.

The product should feel like a producer's instrument rather than a generic file converter: fast to audition, precise to edit, predictable to render, clear about signal quality, and respectful of the source material.

Primary product surfaces are:

- **Generator:** seeded sample and pattern creation, presets, musical parameters and WAV export.
- **CRATE / Sample Intelligence Workbench:** source inspection, chop maps, MPC-oriented timing and non-destructive sample flips.
- **Creative Pack Foundry:** domain-specific packs, full mixes, stems, one-shots, MIDI and manifests.
- **CINEFORGE:** the native offline cinematic sound-family and layered sample-pack generator inside VentuSample.
- **Ventu Audio Suite / Quantum / Humanizer:** the built-in offline processing catalogue and repeatable processing chains.
- **Ventu Session Studio:** multitrack arrangement, MIDI editing and offline mixdown.
- **Creative Session:** a durable record of render intent, source provenance and ordered creative operations.
- **Reaper integration:** typed orchestration, policy, quality advice and delivery coordination around VentuSample's audio-owning engine.

CINEFORGE is a VentuSample subsystem, not evidence of a deployed cloud renderer. Its current documented execution path is local and offline. The scene prompt is metadata; generated Attack, Body and Tail layers are synthesis outputs, not machine-learning source-separation estimates.

## 2. Musical and creative direction

### Core genre vocabulary

The retained creative direction places East Coast hip-hop and trap at the centre, with room for:

- East Coast rap and boom bap;
- modern trap and heavyweight trap;
- Dipset / Neo-Dipset-inspired energy and arrangement vocabulary;
- chipmunk-soul phrasing and pitched soul textures;
- boom-trap revival and modern bounce;
- Dirty South, UK grime and drill-adjacent rhythmic ideas;
- cinematic hip-hop, orchestral accents and gospel-derived harmonic colour.

Regional and language extensions include Philly-influenced pocket and vocal cadence, Russian-language Philly-trap concepts, Ukrainian references, and carefully rights-cleared archival material such as Soviet-era Melodiya recordings. These are optional creative directions, not mandatory presets or claims that a particular recording is cleared for use.

The product should capture broad musical attributes—rhythmic pocket, sampling method, density, texture, arrangement and low-end treatment—rather than reproduce a protected recording or imply endorsement by a named artist or producer.

### Heavyweight production blueprint

The retained production doctrine is translated into practical, measurable controls:

1. **Sample artistry and texture.** Work with deliberate vinyl-like slices, pitched phrases, short musical fragments, controlled saturation and chipmunk-soul-style pitch character. Preserve the original source and render edits to a new destination.
2. **Low-end discipline.** Build a strong kick/sub relationship, audible transient definition and harmonically rich weight without treating clipping or uncontrolled sub energy as quality.
3. **Drum geometry.** Combine boom-bap swing and MPC-style step placement with modern trap energy, syncopation and selected UK-grime rhythmic displacement.
4. **Arrangement weight.** Use intentional drops, recurring motifs, call-and-response, restrained orchestral/gospel colour and clear section contrast rather than adding layers indiscriminately.
5. **Print and evidence.** Keep seeds, presets, source references, processing order and render measurements available so that versions can be compared and repeated.

### Tempo vocabulary

The following BPM values were retained as creative working anchors, not as a closed list of supported tempos or a restriction on the engine:

**86, 93, 117, 140, 147, 150, 155, 159, 166 and 168 BPM.**

The implementation contracts continue to define their own valid tempo ranges. For example, the Creative Session contract and CINEFORGE document define bounded ranges independently of this creative palette.

### Creative prompt language

Earlier creative briefs used phrases such as “Paramount-scale cinematic trap,” “cinematic boom bap,” “Wuxia-inspired heavy boom bap,” “modern trap,” and “Suno-style” prompt workflows. These are creative-brief vocabulary, not claims that VentuSample currently contains a remote text-to-audio service. Prompt text may describe mood and direction; deterministic engine parameters remain the executable source of truth.

## 3. Product and engineering principles

- **Determinism:** identical supported inputs, settings, source material and seed should reproduce the same result within the documented implementation boundary.
- **Non-destructive source handling:** imported audio is read-only; edits and renders go to new destinations.
- **No silent overwrite:** pack creation refuses to replace an existing output directory.
- **Offline-first execution:** analysis, synthesis, processing and export run locally unless a future network feature is separately specified, secured and approved.
- **Honest evidence:** a technical score is not an artistic verdict; estimated BPM, true peak and spectral measurements must be labelled as estimates where appropriate.
- **Bounded resources:** import size, frame count, slice count, render duration, parameter ranges and event counts are validated.
- **Rights and provenance:** the user supplies source rights and licence facts; the application must not infer that a source is public domain or royalty-free.
- **Reviewable automation:** Reaper may propose bounded settings, but user approval is required before a proposal changes the next render.
- **Clear ownership:** VentuSample owns audio-domain DSP, sample generation, synthesis, rendering and pack output. Reaper owns cross-project policy and orchestration. Other repositories may provide generic infrastructure or narrowly verified native adapters, not competing duplicate audio engines.
- **Readable, material UI:** the workstation should be richly composed and tactile without sacrificing legibility, measured-data integrity, keyboard access, reduced-motion preferences or performance.

## 4. Existing implementation map

This section is a navigation map to existing repository evidence. The linked module specifications remain authoritative for detailed parameter ranges, build conditions and limitations.

| Workstream | Current repository evidence | Maturity recorded by the source documents |
|---|---|---|
| Core generator and deterministic output | [README](../README.md), [generator](../src/generator.cpp), [pack manifest](../src/pack_manifest.cpp) | Established native generation and export path |
| CRATE / Sample Intelligence and MPC Workbench | [Workbench specification](SAMPLE_INTELLIGENCE_MPC_WORKBENCH.md), [core](../src/sample_workbench.cpp) | Implemented bounded inspection, chop maps, groove helpers and offline rendering |
| Creative Pack Foundry | [Sound-pack specification](CREATIVE_REFERENCE_SOUNDPACKS_V1.md), [implementation](../src/creative_pack.cpp) | Implemented local domain packs, manifests, music/stem/one-shot/MIDI outputs and CINEFORGE family exports |
| CINEFORGE | [CINEFORGE specification](CINEFORGE.md), [implementation](../src/cineforge.cpp) | Implemented offline procedural family generation; not neural separation or cloud rendering |
| Procedural synthesis | [NEXT-10 synthesis record](engineering/next10/ventusample-procedural-synthesis-core-2026-12-21.md), [core](../src/procedural_synthesis.cpp) | Narrow oscillator, envelope and seeded percussion primitives implemented; broader synthesis graph evidence remains open |
| Quality measurement and advice | [Sample Quality Gate](SAMPLE_QUALITY_GATE.md), [generation quality loop](GENERATION_INTELLIGENCE_AND_QUALITY_LOOP_V1.md), [Quality Director](VENTU_QUALITY_DIRECTOR_V1.md), [core](../src/sample_quality.cpp) | Technical gate and bounded recommendation contracts implemented; no connected production neural inference backend is implied |
| Creative Session | [Session contract](VENTUSAMPLE_CREATIVE_SESSION_V1.md), [core](../src/creative_session.cpp) | Native model and canonical serializer implemented; generator/UI capture, autosave/recovery and session-to-pack linkage remain integration work |
| Offline Session Studio / DAW | [DAW specification](VENTU_DAW_STUDIO_V1.md), [core UI](../src/daw_studio_dialog.cpp) | Offline multitrack engine and editing flow documented; real-time device hosting and several advanced editors remain outside this implementation |
| Audio Script / processing rack | [VAS specification](VENTU_AUDIO_SCRIPT_V1.md), [compiler](../src/audio_script.cpp) | Bounded declarative offline chain compiler and shared engine catalogue |
| Reaper backend binding | [Backend binding](REAPER_BACKEND_BINDING_V1.md), [expression adapter](../src/reaper_expression.cpp) | Typed control-plane binding; VentuSample retains DSP and render ownership |
| Music composition engine | [C# engine](MUSIC_ENGINE_CSHARP.md), [engine source](../engines/Ventu.MusicEngine/README.md) | Optional local composition/rendering path, not a required native-core dependency |
| Production concepts and plug-in catalogues | [133-concept catalogue](PRODUCTION_CONCEPTS_133.md), [Audio Script](VENTU_AUDIO_SCRIPT_V1.md) | Catalogue coverage is mixed; a registered concept is not automatically an executable DSP processor |
| Workstation visual system | [Visual system 2027](uiux/VENTUSAMPLE_VISUAL_SYSTEM_2027.md), [Lobster Noir theme](VENTUSAMPLE_LOBSTER_NOIR_THEME_V1.md) | Shared MORA palette and product-local theme documented; visual changes must not alter signal data |

## 5. Important implementation boundaries

The following distinctions must remain explicit in future documentation and UI:

- The Sample Intelligence Workbench's Crate Scout measurements are bounded diagnostics, not automatic musical judgement, guaranteed transient detection, definitive BPM/key recognition or rights verification.
- A generated stem is a separately rendered target or synthesis layer unless the source specification explicitly proves otherwise. It must not be called sample-exact source separation without such evidence.
- CINEFORGE's Attack / Body / Tail are procedural synthesis layers. Wet is a deterministic reflection variant, not a room reconstruction.
- The Creative Pack Foundry's reference mode adapts a new arrangement from measured characteristics; it is not a request to recreate a copyrighted recording.
- The production concept catalogue contains executable matches, partial matches and catalogue-only entries. Catalogue presence alone is not DSP implementation.
- The Quality Director is a bounded advice/evaluation contract. It is not a connected model, an automatic repair authority or a guarantee of artistic quality.
- Creative Session currently records intent but does not itself prove that a render completed. Render metrics and pack manifests remain evidence for actual output.
- Session Studio is an offline DAW implementation. Do not relabel it as a hard-real-time recording host or promise feature parity with established DAWs.
- The optional VST3 path is constrained by the documented SDK and effect-host boundary. Plug-in state recall, editor embedding, delay compensation, isolation and advanced routing must be described only when verified.
- SaaS/control-plane contracts do not prove remote audio processing, cloud rendering, streaming, external upload or background model inference.

## 6. Continuity rules for future work

1. Read the module contract and existing source before creating a new module.
2. Extend shared generator, pack, timebase, DSP and project models where possible; do not fork a second implementation of the same responsibility.
3. Keep all first-party audio-domain modules in VentuSample. A cross-repository cleanup or migration must be a separate audited task with source and destination inventories.
4. Make the seed, preset/version, source digest, licence label, parameter set and render report traceable where the workflow uses them.
5. Add a regression test for every corrected defect and register relevant native or Python checks in CTest.
6. Distinguish implemented, partial, catalogue-only, planned and unverified work in both docs and UI.
7. Keep a named owner, bounded contract, acceptance evidence and explicit non-goals for every new execution path.

## 7. Source coverage and limitations of this archive

This consolidation uses the accessible retained conversation summary and the current VentuSample main-branch repository snapshot. It includes the remembered product identity, music-production direction, heavyweight production blueprint, tempo anchors, sample/MPC workflow, sound-pack and stem concepts, CINEFORGE, quality processing, VAS, Reaper participation, native workstation direction and the V7–V14 second-wave intent.

It does **not** claim to be an export of every historical message, attachment, audio file or uncommitted local artifact. Original V7–V14 prose that is not present in the accessible retained history is not fabricated here; the companion roadmap is explicitly a normalized reconstruction from recoverable requirements and current implementation evidence.

See [the machine-readable history catalog](VENTUSAMPLE_HISTORY_CATALOG_V1.json), [the reconstructed V7–V14 roadmap](VENTUSAMPLE_V7_V14_ROADMAP_V1.md), and [the repository documentation index](README.md).
