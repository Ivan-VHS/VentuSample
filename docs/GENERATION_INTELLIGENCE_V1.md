# Local Generation Intelligence v1

## Purpose

VentuSample now has a bounded, deterministic local assistant for comparing generation settings. It renders a small number of candidate loops/layers, measures each result with the existing Sample Quality Gate and cadence analyzer, and returns the strongest technical candidate for the producer to review.

This is a transparent heuristic search, **not a neural network, a trained perceptual model or a score for artistic quality**. It does not call remote providers, consume credits, upload audio, change the caller's settings, modify the source sample or start an export.

## Candidate profiles

The first release compares up to eight deterministic renders drawn from four documented parameter profiles:

- Current settings.
- Clean headroom: gentler grit/saturation and a slightly narrower image.
- Transient impact: modestly higher density and saturation.
- Phase-safe width: reduced stereo spread.

Every candidate is independently validated, rendered and analyzed. Ranking prefers a passing technical gate, then a higher technical score, then measured cadence accuracy; ties preserve candidate order. Signal quality and rhythmic alignment are evidence, not substitutes for listening.

## API

`src/generation_intelligence.hpp` exposes:

- `GenerationIntelligenceOptions` — candidate budget (1–8) and minimum technical score.
- `GenerationCandidateReport` — measured score, gate result, cadence and effective settings.
- `GenerationIntelligenceReport` — selected settings, detailed quality evidence and recommendations.
- `optimizeGeneration()` — read-only source analysis and deterministic candidate comparison.

The caller's `Parameters` and optional source `AudioBuffer` are never modified. Source sample rate must match the requested generation rate; resampling is deliberately not implicit. One-shot kits are not scored as though a single kick represented the whole multi-file kit. A kit-level aggregate report is a separate future capability.

## Plugin and federation

The built-in **Generation Intelligence** plug-in exposes the assistant through VentuSample's reviewed native plug-in registry. It only returns a recommendation; export remains a separate user action.

Reaper owns the admission/orchestration contract in `ecosystem/ventusample/generation-intelligence.rpr`. It requires local procedural generation, bounded candidates, no network, no credit provider and no real-time callback. VentuSample remains the only owner of audio rendering and signal scoring.

Pytyliki is not given a duplicate audio implementation. Its role remains generic native mechanisms through an explicit ABI and only after numerical, performance and output-parity evidence. Other repositories are not pulled into the audio graph when their domain contracts do not apply.

## Verification

The native test target `ventusample-generation-intelligence` covers deterministic candidate ranking, bounded options, read-only source handling, sample-rate mismatch rejection and honest one-shot-kit boundaries.

Build the offline core:

~~~sh
cmake -S . -B build -DVENTU_BUILD_DESKTOP=OFF -DVENTU_BUILD_TESTS=ON
cmake --build build --parallel 2
ctest --test-dir build --output-on-failure
~~~

The optional VST3 host still requires an already-installed official Steinberg SDK and is enabled explicitly. This local assistant does not load plug-ins, invoke a model or change VST3 host behavior.
