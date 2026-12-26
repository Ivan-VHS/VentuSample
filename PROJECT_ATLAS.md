# Project Atlas — VentuSample

> One production path connecting the Studio, deterministic generator, native DSP, sampler, routing and export evidence.

**Mission.** Deterministic offline sample generation and audio production workstation combining a Qt desktop shell, seed-based generator, native DSP, sampler workflows, plugin management and render evidence.

## Start here

[README](README.md) · [Architecture](ARCHITECTURE.md) · [Product system](PRODUCT_SYSTEM.md) · [Control Center](control-center/index.html) · [Component catalogue](control-center/catalog.json) · [CI](https://github.com/Ivan-VHS/VentuSample/actions)

## From idea to reproducible crate

```mermaid
flowchart LR
    N0["VentuSample Studio"]
    N1["Project and session graph"]
    N2["Deterministic generator"]
    N3["Native DSP engine"]
    N4["Chop desk and sampler"]
    N5["Plugins and routing"]
    N6["Render receipts"]
    N7["Tests and packaging"]
    N0 --> N1
    N1 --> N2
    N2 --> N3
    N3 --> N4
    N4 --> N5
    N5 --> N6
    N6 --> N7
```

| Stage | Source | Responsibility |
|---|---|---|
| VentuSample Studio | [`src/main.cpp`](src/main.cpp) | Desktop workspace and operator-facing production surface. |
| Project and session graph | [`src`](src) | Project state, assets, presets and session lifecycle. |
| Deterministic generator | [`src/generator.cpp`](src/generator.cpp) | Seeded generation with bounded parameters and reproducible output. |
| Native DSP engine | [`src/native_dsp/block_engine.c`](src/native_dsp/block_engine.c) | Block-based audio processing and real-time-safe primitives. |
| Chop desk and sampler | [`modules`](modules) | Sample slicing, transient mapping, instruments and playback workflows. |
| Plugins and routing | [`src/plugin_manager.cpp · src/stochastic_routing.cpp`](src/plugin_manager.cpp) | Validated effect lifecycle and reproducible signal routing. |
| Render receipts | [`src/generator.cpp`](src/generator.cpp) | Bind graph, seed, parameters, version and output hash to each export. |
| Tests and packaging | [`tests · CMakeLists.txt`](tests) | Check DSP behavior, repeatability and production build contracts. |

## Product contracts

- **Project is the spine:** the session graph owns source assets, generator settings, sample maps, plugin state and export metadata.
- **Deterministic generation:** the seed and bounded parameters are part of the project contract, not hidden UI state.
- **Preview is not render:** playback audition and offline rendering must remain separate paths with independent failure reporting.
- **DSP is bounded:** validate block sizes, numerical ranges, NaN/denormal handling and real-time constraints at native boundaries.
- **Routing is reproducible:** stochastic choices need explicit seeds and cycle validation so a project can be reconstructed.
- **Export is evidence-bearing:** every render receipt should identify inputs, graph version, generator seed, parameter set, build version and output hash.

## Component constellation

The [Control Center catalogue](control-center/catalog.json) remains the source of truth for the Studio workspace, project/session manager, crate browser, chop desk, generator, sampler, DSP engine, plugin manager, stochastic routing, quality tools, CMake build and REAPER integration contracts.

## Verification route

- [Control Center catalogue validator](control-center/validate.py)
- [Repository completeness verifier](tools/verify_repository_completeness.py)
- [CMake build definition](CMakeLists.txt) and [test suite](tests)
- [CI and recorded results](https://github.com/Ivan-VHS/VentuSample/actions)

Do not mark a crate as reproducible until its receipt and output hash are verified. A plugin entry in the catalogue does not imply that every host ABI or third-party plugin has passed compatibility tests.

---
*Atlas schema: v1 · Repository: `Ivan-VHS/VentuSample` · Updated: 2026-12-27*
