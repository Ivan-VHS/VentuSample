# Generation Intelligence & Quality Autopilot

**Status:** implemented as a bounded C++20 offline heuristic search  
**Owner:** VentuSample  
**Scope:** deterministic procedural sample generation and pack export  
**Runtime:** local only; no model download, network inference, or training

## Purpose

Quality Autopilot evaluates a small, controlled set of parameter variants before a pack is exported. It combines the existing deterministic renderer with the existing read-only Sample Quality Gate. The selected parameter set is then used for the normal pack render.

This is an auditable search over the current generator, not a trained neural network and not a claim that numerical metrics can decide musical taste.

## Candidate search

The search evaluates up to 8 candidates in a stable order:

| Candidate | Parameter change |
|---|---|
| baseline | No change |
| density-down / density-up | Density ± step |
| saturation-down / saturation-up | Saturation ± step |
| grit-down / grit-up | Sampler grit ± step |
| stereo-down / stereo-up | Stereo width ± step |
| swing-down / swing-up | Swing ± half-step |
| density-and-saturation-up | Density and saturation + step |

Percent parameters are clamped to 0–100. The mutation step is configurable from 1–20 percentage points. Every candidate uses the same master seed and variation index zero, isolating the parameter changes and making the selected preview reproducible as the first pack variation.

The search is bounded to 1–8 candidates; the native API defaults to four. Search depth is a bounded compute setting, not a quality approval step. A cancellation request is observed between candidate renders; an in-flight candidate render is allowed to finish before the worker stops.

## Scoring

Each candidate is measured by `analyzeSampleQuality()`. Its technical score includes signal validity, clipping, estimated true peak, RMS, DC offset, stereo phase/mono fold-down and available spectral evidence.

The final selection score is:

```text
selection score = 0.85 × technical score + 0.15 × intent-fit score
```

Intent profiles:

- **Balanced:** moderate crest factor and stable stereo correlation.
- **Punch:** attack-to-body ratio and crest factor.
- **Warm:** spectral centroid and combined sub/low-band energy.
- **Wide:** stereo correlation and mono fold-down retention.

All fit scores are bounded to 0–100. A missing measurement receives a neutral fit contribution; it is never silently treated as a perfect result. Ties are resolved by candidate order, so identical inputs remain deterministic.

## Desktop workflow

In the Generator tab:

1. Enable **SMART GENERATION · QUALITY AUTOPILOT**.
2. Select Balanced, Punch, Warm or Wide.
3. Set the search depth from 1 to 8 candidates.
4. Start the ordinary sample-pack export.

The log records the selected candidate, selection score and technical score. Its selected parameter set is used by the existing pack renderer; the normal manifest, cancellation handling and export safeguards remain authoritative.

## API

`generation_intelligence.hpp` exposes:

- `validateGenerationIntelligenceOptions()`
- `optimizeGeneration()`
- `GenerationIntelligenceOptions`
- `GenerationCandidateAssessment`
- `GenerationIntelligenceResult`

The result contains the selected audio preview, selected parameters, every candidate's parameter set and quality evidence, the intent fit, and cancellation/error state. The caller's source sample is read-only. A selected candidate is re-rendered and measured again before it can replace an export buffer; a failed remeasurement blocks it automatically.

## Boundaries and next evidence

- This is a deterministic heuristic search, **not AI/ML inference**. The ecosystem neural contracts remain disabled until a real model runtime, licensed dataset, weights and measured inference path exist.
- Intent fit is a deterministic production preference, not a subjective quality verdict. A candidate is promoted automatically only when it passes the same technical quality gate used by export; no audition or review state exists in the release path.
- A valid analysis does not imply that the quality gate passed. A failed candidate is retained as diagnostic evidence only and cannot be re-rendered for export; if no candidate passes, the search returns BLOCKED.
- Inter-sample true peak is an estimate using the existing analyser, not a mastering certification.
- The offline search does not add device callbacks, VST hosting, or arbitrary plug-in execution.
- CPU cost grows with candidate count. The 12-candidate bound is intentional.

The selected parameter set is an optimization suggestion applied to a new render. The source sample, source path and existing preset files are never overwritten.
