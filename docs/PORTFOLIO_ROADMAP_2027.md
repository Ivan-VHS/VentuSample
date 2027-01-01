# VentuSample — Portfolio Roadmap 2027

**Task:** 2027-01-01-portfolio-roadmap-auto-realization
**Role:** Exclusive audio creation, DSP, beat/sample generation and audio output owner.

## Baseline
VentuSample is a local-first production tool for complete hip-hop beats and organized sample packs. Profiles, BPM, key, groove, sound character and seed drive generation. The native engine owns DSP and deadline-sensitive audio work; Reaper owns creative intent and deterministic orchestration.

## Stages
1. **P0 — Canonical project model.** Unify project, session, profile, source, variation, stem and pack manifests with explicit versions. Gate: schema and migration fixtures.
2. **P1 — Deterministic generation.** Make seeds, source order, slicing, parameter normalization and variation IDs explicit. Gate: golden fixtures reproduce within the declared renderer contract; nondeterministic steps are labelled.
3. **P2 — DSP runtime.** Harden graph execution, buffer ownership, sample-rate/channel conversion, clipping and real-time thread boundaries. Gate: offline quality, callback deadline and sanitizer tests.
4. **P3 — Cohesive packs.** Export organized one-shots, loops, stems and manifests with provenance, generation settings and hashes. Gate: round-trip and missing-source/license tests.
5. **P4 — Integrations.** Consume typed creative intents and emit bounded output receipts for DIND, Noi and game consumers. Gate: versioned adapter conformance; consumers do not duplicate DSP.
6. **P5 — Quality/release.** Add loudness/peak/silence/transient diagnostics, deterministic packaging and offline recovery. Gate: reference fixtures, QC report and checksum agree.

## First slice
Inventory generators and DSP nodes; normalize seed propagation; add one beat and one sample-pack golden fixture; validate provenance and output metadata.

## Cross-repository boundaries
Reaper owns policy and creative job graphs. DIND owns video/animation planning. Noi owns review/playback. Potreby and HopeYouRise emit event intent only; audio buffers and runtime remain in VentuSample.

## Completion
No competing audio-production subsystem is added elsewhere in the portfolio. Audio generation, DSP, mixing and output stay here.