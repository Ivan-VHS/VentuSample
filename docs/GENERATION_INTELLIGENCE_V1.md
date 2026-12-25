# VentuSample local generation intelligence v1

## Scope

This module turns a short production brief into a deterministic starting point and can compare a bounded set of generator variants. It is deliberately local and review-first. It is not a hosted LLM, a trained neural network, or a claim that a numeric score can decide whether a beat is artistically good.

The public API is in src/generation_advisor.hpp:

- adviseGeneration() recognises explicit style, tempo, musical-role, timbre and mix-intent terms. It starts from the caller's settings and changes only fields supported by the brief. Unknown wording preserves the original settings.
- improveGeneration() renders the untouched baseline plus at most seven controlled parameter variants. The hard maximum is eight total renders. Every candidate uses the same seed and the existing deterministic renderer.
- Each candidate is measured by the existing read-only analyzeSampleQuality() path. The objective combines the technical quality gate with target-aware spectral balance, crest-factor and mono-translation heuristics. It does not reward peak loudness by itself.
- A candidate is returned only when it clears the requested score gain. Otherwise the original parameter set is retained.

## Plugin Manager

Two local built-ins expose the same functionality:

| Stable ID | Purpose |
|---|---|
| ventu-creative-advisor | Uses PluginContext::creativeBrief to prepare a parameter suggestion and explain matched intent. |
| ventu-self-improve | Runs the bounded render/measure/compare loop and reports the selected settings or explains why the baseline was retained. |

The brief is capped at 2048 UTF-8 bytes. The self-improvement search accepts 1–8 total candidates, including the baseline. The helper uses only local CPU work and existing generator/DSP code. It does not write project files, overwrite a source sample, change a preset or upload audio.

## Cross-repository capability boundaries

The implementation keeps the actual audio engine in VentuSample. Related repositories contribute contracts and reusable policies, not foreign copies of the audio engine:

- Reaper remains the orchestration/control-plane language. Ventu's optional native bridge is build-time linked and does not discover or execute arbitrary Reaper modules.
- DAK supplies the GENREFLOW genre/MIDI and audio-pipeline admission contracts. Those policies guide interoperability; this module does not claim a new MIDI decoder or device driver.
- SAM supplies the local neural-audio execution boundary: bounded offline worker, no audio-callback inference and no external upload. The available profile is a policy contract, not model weights or a trained inference runtime.
- Kaskad contributes deterministic numerical-analysis patterns for future signal-analysis work. This version relies on the existing C/C++ analyzer rather than duplicating its numerical library.
- Pytyliki contributes bounded compute/resource policy concepts. The current advisor uses a fixed candidate cap and does not read fabricated hardware telemetry.
- OPlague contributes the least-privilege plugin-trust model. It is a policy reference, not an OS sandbox; reviewed native plug-ins still execute in-process.

Remote generation providers remain disabled by generation_provider_policy.hpp. No provider, API key, network call or credit-backed model is enabled by this change.

## Signal-quality doctrine

The analyzer measures sample peak, estimated true peak, RMS, crest factor, DC offset, clipping, stereo correlation, mono fold-down, integrated loudness when measurable, and spectral centroid/flatness/band energy. The search objective treats these as evidence, not as universal mastering targets. A sub-bass render should not be graded against the same spectral target as a melody. The score is a bounded comparison aid, not a mastering standard.

For a final master, use the existing linked true-peak mastering stage and choose the ceiling for the delivery format. Do not compensate for a weak arrangement by pushing gain into a limiter. Leave headroom during generation and check the exported file again.

## Build and verification

The core now compiles src/sample_quality.cpp alongside the advisor. The CTest suite includes ventusample-generation-advisor for brief interpretation, input bounds, reproducible candidate selection and the hard candidate cap.

\`\`\`sh
cmake -S . -B build -DVENTU_BUILD_DESKTOP=OFF -DVENTU_BUILD_TESTS=ON
cmake --build build --parallel
ctest --test-dir build --output-on-failure
\`\`\`

## DAW and VST3 status

This module does not change the DAW or claim new VST3 formats. The current DAW engine supports the documented portable mixer/transport/record/bounce graph, while session persistence/recovery, MIDI piano-roll and instrument playback, advanced editing, and automatic plug-in delay compensation remain separate work. The optional VST3 component is an audio-effect host adapter and requires a user-supplied local Steinberg SDK. It is not a VST3 plug-in binary generator, does not yet host VST3 instruments/MIDI, and does not sandbox third-party native code. See docs/DAW_ENGINE_V1.md and docs/VST3_PLATFORM_V1.md.
