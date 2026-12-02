# VentuSample — deterministic render contracts and audio evidence

> Version: 1.0.0  
> Date: 2026-12-02  
> Status: offline audio-engine architecture proposal  
> Boundary: deterministic sample workstation, not a real-time DAW or plugin host

## 1. Target

Make every rendered sample pack reproducible from a complete, versioned render description. Keep the existing seed-driven generator, offline DSP graph, bounded PCM16 WAV workflow and versioned pack formats as the implementation base.

## 2. RenderPlan

Define a canonical render plan that records:

- render schema and engine version;
- selected profile and preset versions;
- root seed and deterministic sub-seed derivation rule;
- tempo, meter, phrase length and groove parameters;
- generator parameters and enabled DSP modules in execution order;
- module IDs, parameter defaults and automation/variation rules;
- source WAV digests and slice/resampling choices;
- output format, sample rate, channel layout and frame limit.

All stochastic choices derive from explicit seeds. Avoid hidden global random state, time-based defaults and order-dependent seed consumption. Changing one module must not silently reshuffle unrelated random streams; derive sub-seeds from stable module/role identifiers.

## 3. Deterministic processing graph

Represent offline processing as a typed, ordered graph with explicit node IDs, input/output formats, channel layout, latency, parameter ranges, state initialization and resource budget.

Each module declares:

- accepted sample formats and channel counts;
- parameter bounds and units;
- state reset behavior;
- finite-value handling;
- latency/delay and feedback bounds;
- deterministic seed requirements;
- clipping and headroom behavior.

Reject invalid graph connections before rendering. Do not allow undocumented feedback cycles or unbounded delay buffers.

## 4. Audio truth and measurement boundaries

Keep distinct metrics separate:

- sample peak;
- true-peak estimate and interpolation method;
- RMS and crest factor;
- DC offset;
- spectrum/centroid/rolloff;
- loudness metrics only when a named, validated algorithm and test vectors exist.

The current mastering contract does not establish LUFS/EBU R128 compliance. Do not add a loudness-compliance badge or claim. A sample-peak guard does not guarantee true-peak compliance. Every measurement records channel policy, windowing, oversampling/interpolation method, units and algorithm version.

## 5. Render manifest and provenance

Each pack manifest binds RenderPlan digest, engine/build identity, input source digests, generated WAV digests, format, sample rate, channels, frame count, analysis results and warnings. Preserve format-v1 compatibility while incrementing the schema for breaking changes.

A digest proves byte identity, not ownership or licensing. Imported sample provenance and user responsibility for source rights remain explicit.

## 6. Regression strategy

Build a golden render corpus with fixed seeds and bounded inputs:

- identical build + identical plan -> byte-identical output;
- different seeds -> controlled variation, not empty or malformed output;
- invalid parameters -> deterministic typed rejection;
- DSP graph limits -> clipping, feedback and memory bounds enforced;
- stereo invariants -> channel linkage and pan/phase behavior checked;
- WAV round-trip -> headers, frame counts and samples preserved;
- resampling -> expected pitch ratio and boundary behavior;
- analysis -> known reference signals with declared tolerances.

Cross-platform byte identity must not be promised until compiler, floating-point and DSP execution differences are controlled. Use tolerance-based comparisons for declared portable tests.

## 7. CRATE and workflow surface

Keep Crate/Chop/Pocket/Drum/Loop/Arrangement/Texture/Mix/Print as a production workflow over the offline engine. A UI room is not a DSP capability. Every control maps to a documented parameter, a real operation and an observable result.

## 8. Acceptance criteria

The proposal is implemented when RenderPlan serialization is canonical, sub-seed derivation is stable, modules expose parameter/format contracts, manifests bind exact inputs and outputs, and the golden corpus runs in CI. The work does not create a live audio engine, DAW, VST/AU host or automatic genre recognizer.
