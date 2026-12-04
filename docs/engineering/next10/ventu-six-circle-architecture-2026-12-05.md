# NEXT-10: Ventu six-circle architecture

**Date:** 2026-12-05  
**Repository:** `Ivan-VHS/VentuSample`  
**Baseline:** `4b4cb9c01d8d756e28b62967655a969a085fd2e3` (`main`)  
**Working branch:** `docs/ventu-six-circle-architecture`  
**Outcome:** Reconcile the supplied six-circle manifesto with the actual offline audio/DSP product and record a durable, testable architecture decision without introducing incompatible kernel, device, network or language assumptions.

## Known / Inferred / Unknown

### Known
- The repository's project contract declares C++20, optional Qt 6 Widgets, CMake and a portable scalar offline renderer.
- The accepted architecture keeps Qt outside the core, uses bounded C11 compatibility DSP, and puts WAV/manifest/Reaper adapters at I/O boundaries.
- The repository contains explicit generator, stochastic routing, audio evidence, diagnostics, telemetry, mastering, session/preset and UI modules with native tests.
- Existing project constraints prohibit hardware/driver control, implicit native-library loading, live capture, real-time playback and network telemetry.
- The current main branch has CI runs queued; their completion has not yet been observed.

### Inferred
- The supplied six-circle model can be adopted as a conceptual dependency/ownership map if each circle is translated to VentuSample's existing domain.
- Existing source ownership and build targets should remain the implementation source of truth; no directory-wide reorganization is needed.
- The manifesto's general discipline principles can strengthen architecture rules, but its C17, hardware, interrupt, TCP/IP, secure-boot, AES/TLS, and SAMBU assumptions do not describe this product.

### Unknown
- Whether any lower-level module currently violates the mapped dependency rules beyond the evidence in the reviewed architecture/build documents; a full source-level dependency audit is outside this documentation change.
- Whether current queued upstream CI runs will pass on main or on this branch.
- Whether all public APIs have exhaustive tests; no blanket coverage claim is made.

## Rolling ten-stage forecast

| # | Stage / outcome | Dependency | Acceptance evidence | Risk / contingency | Confidence | Status |
|---:|---|---|---|---|---|---|
| 1 | Inspect repository contract, architecture, build graph, tests and CI state | None | Relevant files and exact baseline revision captured | Large repository; restrict audit to ownership and governing sources | High | Verified |
| 2 | Translate the six-circle model into six VentuSample domain layers | Stage 1 | All six layers mapped to existing ownership and explicit non-goals in ADR-0003 | Avoid implying a kernel, real-time engine or network stack | High | Verified |
| 3 | Record the adaptation as an architecture decision | Stage 2 | ADR-0003 created with rules, language policy, scope and verification gates; remains Proposed pending review/merge | Must not conflict with ADR-0001/0002 | High | Verified |
| 4 | Reconcile the architecture guide with the decision | Stage 3 | `docs/ARCHITECTURE.md` contains the mapping and dependency direction | Avoid duplicating existing target ownership material | High | Verified |
| 5 | Connect contributor and architecture indexes to the canonical decision | Stages 3–4 | ADR index, docs index and AGENTS instructions all link to ADR-0003 | Keep references canonical and relative | High | Verified |
| 6 | Validate changed Markdown structure and internal references | Stage 5 | All 66 relative Markdown file links across five changed documents resolve against the branch tree | Remote-only editing limits local checker availability | High | Verified |
| 7 | Check language/build scope and CI source-of-truth statements | Stages 3–5 | CMake, project contract, README, AGENTS and language profile agree on C++20/C11/offline scope; removed a duplicate unused workflow-name override because the auto-merge script reads its canonical policy file | Do not claim the aspirational SAMBU toolchain exists; verify the exact workflow diff | High | Verified |
| 8 | Observe branch CI and run any available targeted checks | Stage 7 | On inspected head `09aec1306c582036451bec92c0f94b72d2a12c0e`, 33 check runs were registered: 32 queued/pending and one skipped; 25 workflow runs included 14 queued, 9 pending and two orchestration failures without job details. No source-test pass is asserted; a later head update retriggers PR checks | Hosted CI may remain queued; distinguish runner/workflow orchestration from actual test results | Medium | In progress |
| 9 | Review the complete branch diff for drift and unintended scope | Stages 6–8 | Seven-file diff reviewed; changes are documentation plus removal of one unused CI environment override; no source, build graph, ABI or audio data-contract changes | Any new contradiction returns to stages 3–5 | High | Verified |
| 10 | Open a focused pull request with evidence and remaining limitations | Stage 9 | Draft PR #312 opened at https://github.com/Ivan-VHS/VentuSample/pull/312; ADR-0003 remains Proposed | Do not merge or claim approval without the configured gate | High | Verified |

## Execution log

- **2026-12-05 — Reconnaissance:** inspected the 695-entry recursive tree, `AGENTS.md`, repository contract/hierarchy, architecture guide, CMake ownership, ADR-0001/0002, quality standard, tests inventory and current main workflow queue.
- **Decision boundary:** implement the six circles as conceptual product layers, not as a forced filesystem layout. Preserve C11/C++20 and the existing audio domain contract.
- **2026-12-05 — Stages 2–5:** translated the six circles to current audio ownership; created ADR-0003 (Proposed); updated the architecture guide, ADR index, documentation index and `AGENTS.md`.
- **2026-12-05 — Stages 6–7:** checked 66 relative Markdown file links across five changed documents against the 697-entry branch tree; all resolve. Reconciled the language/build statements with `.vhs/language-profile.v1.json`, `project-contract.json`, `CMakeLists.txt`, README and existing ADRs. Confirmed that the auto-merge script reads `required_workflows` from its versioned policy file and does not consume the duplicate workflow environment variable; removed that unused override from `.github/workflows/verified-auto-merge.yml`.
- **2026-12-05 — Stages 8–10:** opened draft [PR #312](https://github.com/Ivan-VHS/VentuSample/pull/312). The latest inspected head returned 33 check runs (32 queued/pending, one skipped) and 25 Actions workflow runs (14 queued, 9 pending, two orchestration runs completed with failure/startup-failure but no jobs available through the API). Source build/test outcomes remain unverified. The PR is intentionally not merged; any later head change retriggers checks.
