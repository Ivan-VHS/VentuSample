# NEXT-10: Automatic sound completion engine

- **Status:** In progress
- **Branch:** `feature/sonic-completion-v1`
- **Primary owner:** VentuSample domain-integration engineering
- **Outcome:** Analyze a selected offline audio buffer, choose only relevant trusted DSP modules from the existing Quantum Audio catalog, build a deterministic inspectable chain, apply it transactionally, and report measurable before/after evidence.

## Known / Inferred / Unknown

### Known
- VentuSample is an offline audio product with a C++20 DSP core and C11 compatibility kernels.
- `quantum_audio` already provides a 133-module catalog and bounded, ordered, transactional chain execution.
- `audio_diagnostics`, `audio_loudness`, and `mastering` provide read-only signal checks, gated loudness analysis, and a linked true-peak limiter.
- The generic `PluginManager` is a command/workflow registry; it does not process audio buffers. It must not be overloaded as a DSP host.
- Arbitrary manifest entrypoints, DLLs, shared libraries, scripts, live audio devices and network fallback are outside the accepted product boundary.

### Inferred
- The safest first implementation is a curated completion catalogue backed by existing built-in Quantum Audio processors, with deterministic rule-based selection.
- “Ideal sound” must be expressed as a target profile and measurable thresholds, not an absolute or guaranteed quality score.
- A plan should be bound to the analyzed buffer so stale plans cannot be applied to changed audio.

### Unknown
- The exact user-facing profile controls and Qt workflow are not specified; this increment will deliver a public core API and a documented integration point without expanding the already fragile desktop UI.
- Perceptual quality still requires listening and reference-track evaluation; numeric heuristics can only identify a bounded set of measurable gaps.

## Rolling ten-stage horizon

| # | Stage / outcome | Dependency | Evidence / acceptance gate | Risk / contingency | Confidence | Status |
|---:|---|---|---|---|---|---|
| 1 | Confirm plugin, DSP, signal-analysis and offline-render contracts | Repository reconnaissance | Existing headers, callers, tests and ADRs reviewed; no API collision | Existing DSP surfaces overlap conceptually; keep the audio catalog separate from command plugins | High | Verified |
| 2 | Define target profiles, measurable signal metrics and curated completion catalogue | Stage 1 | Public header defines typed settings, gaps, analysis, plan and result; invalid settings are rejected | Avoid unsupported “perfect” claims; expose warnings and unknown measurements | High | In progress |
| 3 | Implement deterministic signal analysis and candidate selection | Stage 2 | Same input/profile yields identical ordered plugin plan; candidate IDs resolve in existing registry | Thresholds may be genre-dependent; make them profile-owned and conservative | High | Predicted |
| 4 | Implement stale-plan checks and transactional chain + final mastering commit | Stage 3 | Changed source rejected; any plugin/mastering failure leaves caller buffer unchanged | Keep processing on a private AudioBuffer copy | High | Predicted |
| 5 | Integrate the module into the existing C++20 core build | Stage 4 | New source is part of ventusample_core; no unrelated target changes | CMake target ordering may expose missing declarations | High | Predicted |
| 6 | Add positive, negative, boundary, deterministic and rollback tests | Stages 2–5 | Dedicated CTest target covers catalog, planning, mono/stereo, silent, clipping, invalid data, stale plan and commit | DSP thresholds need stable synthetic fixtures and tolerances | High | Predicted |
| 7 | Add user-facing documentation and reproducible API example | Stages 2–6 | Documentation lists selected modules, target profiles, limitations and example usage | Do not imply external plugin loading or real-time hosting | High | Predicted |
| 8 | Run focused build/tests and repair regressions | Stages 5–7 | CMake configure/build and focused CTest results captured | Mainline currently reports separate desktop/CI failures; distinguish baseline from introduced failures | Medium | Predicted |
| 9 | Run broader native/quality verification and inspect exact diff | Stage 8 | Relevant core, DSP, mastering and compatibility checks completed; full diff reviewed | Qt desktop build is a separate known-risk surface; avoid unrelated fixes | Medium | Predicted |
| 10 | Deliver a reviewable feature branch and refresh downstream roadmap | Stage 9 | Commit/PR link, test evidence, limitations and next horizon recorded | Do not merge or publish a release without separate request | High | Predicted |

## Execution constraints

- Use only the existing in-process Quantum Audio DSP implementation and the existing offline mastering API.
- Preserve deterministic processing, bounded buffers, mono/stereo layouts, sample rate, frame count, metadata and source immutability on failure.
- The planner must not add an effect just to fill a chain. It may return an empty chain and concrete warnings.
- Source clipping is irreversible evidence: peak limiting may prevent additional overs, but must not claim to reconstruct clipped samples.
- No general “quality score”, cloud model, automatic download, arbitrary code execution, VST/AU host or live-device path is introduced.
