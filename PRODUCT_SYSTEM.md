# VentuSample Product System

**VentuSample exists to generate hip-hop beats and sample packs.** These are the product's two primary creative workflows and the only destinations that should dominate the desktop shell.

## Primary workflows

| Workflow | Primary result | Current native generator target |
|---|---|---|
| **Beat Generator** | A complete, repeatable beat that can be auditioned, refined and printed | Full Loop |
| **Sample Pack Builder** | An organized, cohesive collection of one-shots with a versioned manifest | One-Shot Kit |

Melody, drums and bass are layer-focused Beat Generator targets. Source import, chopping, sound design, DSP, quality analysis, playback, MIDI and export are shared supporting stages. They should strengthen the beat or pack rather than create new competing product centres.

## Shared production system

Both workflows use the same existing C++20/C11 generator, seed derivation, audio rendering, quality analysis and export contracts. The primary route is:

```text
Creative intent → profile and groove → deterministic render
  → audition and compare → refine → WAV / manifest / optional MIDI
```

Keep the workflows distinct at the user-facing outcome level, but reuse the same implementation wherever their processing stages overlap. Do not introduce a second audio-generation engine.

## Product surface hierarchy

1. **Primary workspace:** Паки и биты — opens by default.
2. **Primary actions:** BEAT GENERATOR and SAMPLE PACK BUILDER.
3. **Adjacent result surface:** generated files, manifest and audition.
4. **Supporting workspaces:** Аранжировка and DSP и эффекты.
5. **Auxiliary extensions:** application/game/system sound packs and advanced experiments.

DAW, arrangement, plug-in hosting, audio-device tools and analysis remain reachable. They must not outrank beat or pack creation in the title, header, default workspace, primary navigation or release description.

## Canonical policy and evidence

- [Product direction and acceptance contract](docs/PRODUCT_DIRECTION_PACKS_BEATS_V1.md) — normative product hierarchy and release acceptance.
- [Machine-readable product policy](product-core/product-direction.v1.json) — stable IDs, primary targets, shared pipeline and navigation constraints.
- [Feature matrix](docs/FEATURES.md) — implementation status and boundaries.
- [CRATE production workflow](docs/CRATE_PRODUCTION_SUITE.md) — producer-facing beatmaking workflow.
- [Ventu DAW Studio v1](docs/VENTU_DAW_STUDIO_V1.md) — secondary arrangement capability and its explicit limits.

The CTest gate `ventusample-product-direction` checks that the primary workflow names, targets, UI entry points and localized README positioning remain aligned.

## Output and engineering rules

- Primary rendering is local and offline.
- Seed and generation parameters are explicit and reproducible.
- The pack manifest describes the actual files and format written by the renderer.
- Source audio remains user-controlled and is never silently overwritten or uploaded.
- Existing output folders are not silently replaced.
- Offline rendering remains separate from preview playback.
- A feature claim requires implementation evidence from source, schema, fixtures or tests; a concept screen or document is not proof of shipped behaviour.
