# VentuSample — CrateGraph Sample-to-Arrangement Workstation

**Signature feature:** a single production graph that turns source material into a reproducible sample, musical arrangement, mix and final print.

## The recognizable creative flow

**Source → Chop → Pocket → Sound Design → Arrangement → Mix → Print.**

A session is one versioned **CrateGraph**. Its source identity, seed, graph, processing settings and export receipt stay connected from the first chop to the final render.

## The product's defining modules

- **Crate:** source material, metadata, presets, seed, graph and history.
- **Chop Desk:** non-destructive slicing, transient marks and pitch/playback mapping.
- **Pocket Engine:** musical time, groove, swing and rhythmic variation.
- **Tone Lab:** sampler voices, synthesis, filters, saturation and modulation.
- **Route Graph:** explicit buses/effects with cycle and latency checks.
- **Print Engine:** deterministic offline rendering and export.
- **Meter Room / Session Receipt:** analysis, provenance, settings and output hashes.

These are cohesive modules inside VentuSample's audio engine—not separate audio products.

## Canonical implementation authority

- [System architecture](ARCHITECTURE.md) — CrateGraph, realtime/offline lanes and audio ownership.
- [Repository overview](README.md) — DAW foundation and current V1 boundaries.
- [Release trust guidance](docs/RELEASE_TRUST.md) — signing and provenance constraints.

## Portfolio ownership

VentuSample is the **only audio production and DSP owner** in the Ivan-VHS portfolio. Noi may play ordinary video audio and DIND may reference delivered WAV/stem artifacts, but they must not implement duplicate synthesis, mastering, sample-generation or general audio-routing engines.

## Verification and truthful maturity

Use the repository CMake/CTest workflow and DSP golden fixtures. Offline deterministic print and realtime playback have different acceptance rules: the realtime callback must not allocate, block on locks or perform file/network I/O. Existing DAW V1 gaps remain explicit; this product core does not claim mature-DAW feature parity.
