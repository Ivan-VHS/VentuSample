# VentuSample Product System

## Product identity

**VentuSample is a beat and sample-pack generator.** Its primary promise is to help a producer move from a musical direction to a finished beat or a cohesive sample pack through one local, repeatable workflow.

The product has exactly two primary creative workflows:

1. **Beat Generator** — create, vary, audition and print complete hip-hop beats and their musical layers.
2. **Sample Pack Builder** — create cohesive collections of one-shots and reusable samples with organized files and verifiable metadata.

The primary product is not a general-purpose DAW, plug-in host, audio laboratory or collection of unrelated utilities.

## Primary user outcomes

### Beat Generator

- A full loop is the default beat outcome.
- Melody, drums and bass remain available as layer-focused targets.
- Style profile, tempo, key/scale, phrase length, pocket, swing, humanization and sound character are controlled from one coherent generation setup.
- Every variation has an explicit, reproducible seed.
- A user can compare, audition, refine and export the selected result.
- Processing and quality controls improve the beat; they do not become a separate destination users must visit to finish it.

### Sample Pack Builder

- One-Shot Kit is the current native pack-generation target.
- A pack is an organized collection, not merely a folder containing unrelated WAV files.
- Its contents use consistent export settings, meaningful names and a versioned manifest.
- Seed and parameter provenance are preserved so a pack can be regenerated.
- Source import, chop, pitch, resampling and quality checks are subordinate steps in pack creation.
- Existing output folders are never silently overwritten.

## One shared creative pipeline

```text
Creative intent
  → profile + tempo + key + groove
  → source / synthesis / rhythm configuration
  → deterministic generation and variation
  → local audition + quality inspection
  → refinement
  → WAV / MIDI sidecar + versioned pack manifest
```

The Beat Generator and Sample Pack Builder share the existing C++20/C11 generation, DSP, seed, sample-quality, render and export components. Their user-facing workflows should stay distinct where their outputs differ, but there must not be a second competing generation engine.

## Navigation and product hierarchy

The desktop shell must communicate the hierarchy immediately:

- The first workspace is **Паки и биты** and opens by default.
- Two clear primary actions are **BEAT GENERATOR** and **SAMPLE PACK BUILDER**.
- The main generation action reflects the selected target: full beat, layer or sample pack.
- Generated outputs and pack manifests are one step away from the creator.
- DAW/arrangement and DSP/effects are secondary workspaces.
- Creative Pack Foundry for application/game/system audio is an extension, not the default pack workflow.
- About text, app title, help, documentation and release descriptions all describe the same two primary outcomes.

No secondary module may occupy the primary action hierarchy ahead of beat or pack creation.

## Supporting capabilities

These features remain valuable only in service of the primary promise:

| Supporting capability | Its product job |
|---|---|
| CRATE workflow | Shared beatmaking vocabulary and end-to-end producer route |
| Source browser and Sample Workbench | Inspect, chop, map, pitch and prepare user-selected source material |
| Rhythm and musical-time tools | Build a stronger pocket, swing and phrase variation |
| DSP / texture / mastering | Shape and protect generated material |
| Quality analysis | Catch technical faults and help compare candidate renders |
| Playback | Audition generated files and compare takes |
| MIDI export | Provide a useful hand-off for beat arrangements |
| Multitrack arrangement / DAW | Optional continuation after the beat or pack exists |
| Creative Pack Foundry | Specialized application, game and system sound-pack use cases |

A supporting capability must not introduce a duplicate set of project types, navigation roots or media-generation engines.

## Output and trust contract

- Generation is local and offline in the primary workflow.
- Explicit inputs and seed are recorded in output metadata.
- WAV format, sample rate, parameters and pack-schema version must match the actual renderer and tests.
- Pack manifests describe what was actually rendered; metadata must not claim features that were not produced.
- Source files remain user-controlled. The app must not silently upload, rewrite or replace them.
- Existing output folders must not be overwritten.
- Playback remains separate from deterministic offline rendering.
- DAW, device and plug-in claims must follow their own documented implementation boundaries.

## Priority rule for future work

Every proposed feature is evaluated against one question:

**Does it materially improve beat generation, sample-pack cohesion, creative iteration or reliable export?**

If yes, integrate it into an existing stage of the shared pipeline. If it is useful only after a beat or pack has been produced, keep it secondary. If it does neither, it does not belong in the primary product roadmap.

Prefer composing existing generator, chop, sample-quality, DSP, render and manifest components over creating duplicate subsystems.

## Completion evidence

A release is product-aligned only when:

- The desktop application opens on the beat/pack workspace.
- Beat and pack creation are the two most visible actions.
- Both paths use the shared generator and export contracts.
- A completed beat or pack can be auditioned and found from the result/library surface.
- Seed, parameters, filenames and manifest agree with the files on disk.
- The product-direction contract test passes.
- Documentation and UI no longer present DAW or miscellaneous utilities as the product's primary purpose.
