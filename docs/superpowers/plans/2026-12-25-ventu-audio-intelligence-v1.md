# Ventu Audio Intelligence Assist v1 Implementation Plan

> **For agentic workers:** Use the existing repository conventions and implement each task as a small, testable slice. Steps use checkbox syntax for tracking.

**Goal:** Add a local deterministic assistant that derives safe generation/finishing guidance from measured VentuSample audio, recommends a real VAS chain and gates export/candidate promotion.

**Architecture:** Reaper owns validation, recommendations and explicit action admission. VentuSample's existing C++20 DSP, `LivingAudioEnhancer`, mastering, VAS interpreter and exporter remain authoritative. A VAS preset supplies the audible chain; it does not claim to be an AI model.

**Tech Stack:** Reaper `.rpr`, Ventu Audio Script `.vas`, Markdown documentation and GitHub Actions workflow configuration.

**Spec:** `docs/superpowers/specs/2026-12-25-ventu-audio-intelligence-v1.md`

## Global Constraints

- Preserve offline-first deterministic rendering and the existing C++20/C11 DSP ownership.
- Keep all new executable product logic in Reaper `.rpr` or Ventu Audio Script `.vas`.
- Do not add audio-domain logic to Pytyliki or OPlague; neither owns DSP.
- Do not represent OPL/OPLAG or the unfinished VENTU `.vnt` frontend as an executable audio runtime.
- No neural inference, remote provider, billing, upload, background recording or audio callback work.
- Do not execute unreviewed VST3 binaries; retain explicit trust and SDK gates.
- Preserve existing export compatibility; PCM16 remains the default for existing callers.

## Review Focus

- Snapshot arrays with missing, wrong-type, non-finite or out-of-range fields must fail closed.
- Spectral energy percentages that do not sum to 100% must be rejected.
- Mono input must not receive a stereo-width recommendation.
- A hot or phase-inverted candidate must not pass the quality gate.
- Float32 export must reject TPDF dither and every export must require a local destination and explicit approval.

---

### Task 1: Reaper audio-intelligence contract

**Files:**
- Create: `integrations/reaper/audio_intelligence_v1.rpr`
- Test: `tests/reaper_audio_intelligence_v1.rpr`

**Interfaces:**
- Consumes the 19-field quality snapshot and five-field generation intent from the spec.
- Produces a 14-field assist profile, export admission decisions, and candidate-review decisions.

- [ ] Write positive and negative tests for snapshots, intent bounds, deterministic output, mono width, clipping/phase findings, export admission and A/B promotion.
- [ ] Run the Reaper reference runtime against the test and observe failures for missing functions.
- [ ] Implement validation, findings, bounded profile derivation, local export admission and human-approved candidate gating.
- [ ] Run the Reaper reference runtime and verify the exact `VENTUSAMPLE_AUDIO_INTELLIGENCE_V1:PASS` marker.

### Task 2: Ventu Audio Script heavyweight chain

**Files:**
- Create: `examples/audio-scripts/heavyweight-punch.vas`

**Interfaces:**
- Uses existing Quantum DSP module IDs: `quark-confiner`, `top-quark-mass`, `pion-punch`, `bag-model-limiter` and `coherence-meter`.
- Remains an offline, deterministic, user-selected chain.

- [ ] Author conservative bounded parameters and preserve a final measurement stage.
- [ ] Cross-check each module ID against the shipped Ventu catalogue and the VAS parser's current schema.
- [ ] Keep the script separate from live callback processing and automatic export.

### Task 3: Documentation and CI integration

**Files:**
- Create: `docs/AUDIO_INTELLIGENCE_ASSIST_V1.md`
- Modify: `.github/workflows/reaper-policy.yml`

- [ ] Document data shape, parameter-to-engine mapping, safe usage and explicit non-goals.
- [ ] Add the new Reaper source and test to workflow path filters.
- [ ] Add CI steps to parse and execute the Reaper contract test.
- [ ] Run all available checks or report the exact remote Actions result; do not claim full native/Qt/VST3 verification from a Reaper-only check.

