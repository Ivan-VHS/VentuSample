# VentuSample Studio Production Quality Fabric v1

**Purpose:** unify the existing VentuSample generator, 332-module offline DSP rack, signal-quality analysis, mastering, export, Reaper policy and the relevant cross-repository contracts behind one repeatable production path.

This change adds orchestration and admission logic. It does not replace or silently rewrite the existing C++20/C11 audio engines.

## 1. Production path

The new Reaper contract is integrations/reaper/studio_production_quality_v1.rpr; its executable conformance fixture is integrations/reaper/studio_production_quality_tests.rpr.

The intended local path is:

1. Validate genre, tempo, swing, arrangement length, variation count and seed.
2. Freeze the generator version and derive an independent deterministic seed per variation.
3. Generate audio and MIDI/event content through the existing Ventu generation services.
4. Apply the existing 332-module namespaced rack without flattening each engine's parameter scale.
5. Apply deterministic stochastic routing where requested.
6. Apply the opt-in Living Audio Enhancer.
7. Apply the existing linked-channel mastering and true-peak limiter.
8. Run the existing Sample Quality Gate and inspect peak, RMS, DC, loudness (when duration supports it), spectrum, stereo correlation and mono fold-down.
9. Export to a new local file, then record the render manifest and checksums.

The production contract emits an offline render plan; the actual DSP is still executed by VentuSample's native renderer through the existing offline worker. Reaper does not synthesize, filter or process audio in the callback.

## 2. Better sound without destructive loudness chasing

“Fatness” is treated as a combination of harmonic density, transient shape, low-frequency stability and mono compatibility—not simply raising the master fader.

The existing Living Audio Enhancer already provides bounded oversampled saturation, DC blocking, transient shaping, harshness reduction, low-frequency side filtering, Mid/Side width, seeded character and lookahead safety. The profile added here exposes a controlled starting point: 4× oversampling, 150 Hz low-end mono boundary, restrained width and moderate saturation/punch. The chain can be bypassed to preserve the old render identity.

Mastering uses the existing stereo-linked lookahead limiter and inter-sample peak recheck. The example profile targets −1 dBTP. This is a delivery ceiling, not a request to force every sound to the same RMS/LUFS level. LUFS normalization is explicitly false because the current mastering API records gated integrated loudness but does not implement LUFS targeting/normalization. Preserve transients and headroom; never “improve” the meter by clipping.

The quality score remains a deterministic technical heuristic. It is not a trained perception model and cannot judge taste, arrangement, originality or genre authenticity. The Reaper gate refuses malformed measurements, clipped samples, true-peak overs and Error-level reports; a low score triggers bounded automatic correction or a hard technical block; no review queue is created.

## 3. Generation and self-improvement

The generation request is bounded to 1–64 variations, a u32 seed and explicit density/energy controls. Variation seeds are deterministic so that a producer can reproduce a result and compare A/B candidates.

Self-improvement is a measured proposal loop:
- analyse the current render;
- apply safe, allow-listed DSP corrections to the private render buffer;
- remeasure the corrected signal and record before/after evidence;
- if a render remains below the profile, render bounded deterministic candidates from derived seeds;
- retain the highest-scoring candidate that passes every hard invariant, otherwise block the export.

The policy never overwrites the active preset, source sample or project automatically. A candidate is promoted automatically only when the same versioned quality gate passes; failed candidates are discarded without human triage.

## 4. AI assistance: what is active and what is not

**Active:** the native render pipeline performs DC correction, linked true-peak limiting, stereo-side reduction when phase/mono evidence requires it, and bounded deterministic re-rendering when a candidate fails. It records the before/after metrics and only exports a passing result.

**Policy-only:** the new model descriptor validates SAM's reaper.neural-network.v1 shape together with DAK's bounded user-CPU limits (1–512 vector widths, up to 16 MiB model storage and up to 65,536 steps). Model metadata must match a verified SHA-256 asset identity, run only in a bounded offline worker, and prohibit network upload and callback execution. The current repository does not ship the neural runtime or model weights, so model admission remains closed until those assets are actually installed and verified.

**Not enabled:** the current Ventu provider policy still disables neural model inference. A valid model descriptor is not proof that a model file, inference runtime, trained weights or audio model are installed. Cloud generation, remote inference, paid APIs and remote audio upload remain disabled. No claim of Suno-level or general-purpose neural music generation is made.

## 5. Plug-ins and VST3

OPlague now has a metadata-only OPLAG audit profile for VST3 inventory. It prohibits DLL loading, driver installation, network access and plug-in execution during inspection. Untrusted or malformed records are rejected or quarantined.

The separate Ventu VST3 host remains limited to explicitly selected, trusted mono/stereo Float32 audio effects. Native VST3 code currently runs in process: OPlague's read-only inspection profile is not an OS sandbox and does not isolate a loaded binary.

Not yet implemented in the current VST3 host: instruments/VSTi, MIDI instrument execution, sidechain or multi-bus layouts, embedded vendor editors, persistent plug-in state and automatic plug-in delay compensation. A plug-in policy declaration does not create these host capabilities.

## 6. Full DAW boundary

Ventu already contains two related surfaces that must not be conflated:

- The main audio graph / optional VST3 host has a real native audio-processing path and bounded callback policy, but the repository does not claim a complete low-latency recording/monitoring workstation.
- The separate offline Session Studio documents multitrack clips, MIDI note editing, project save/load, undo/redo, and WAV/SMF export. It is an offline authoring/render path, not evidence of a realtime MIDI instrument host or a general VST3 DAW.

| Capability | Current status |
|---|---|
| Generator, seeded variations and sample-pack export | Implemented native services |
| Unified 332-module offline DSP rack | Implemented |
| Living Audio Enhancer and linked true-peak mastering | Implemented, opt-in |
| Technical Sample Quality Gate | Implemented, read-only |
| Offline Session Studio, clips and MIDI authoring/export | Separate offline implementation |
| Optional VST3 mono/stereo Float32 effects | Limited host implementation |
| VST3 instruments / MIDI instrument host | Not implemented |
| VST3 sidechain/multi-bus host | Not implemented |
| VST3 editor embedding and persistent plug-in state | Not implemented |
| Automatic plug-in delay compensation | Not implemented |
| Full live recording, monitoring and hardware loopback | Not established by the current offline contracts |
| Crash recovery / autosave for every DAW surface | Not established |
| Time-stretch, take lanes, comping and full waveform editing | Follow-on work |

The next DAW stages require a single canonical project/session schema, transport clock and routing model, real-time/device integration tests, plug-in state serialization, PDC tests, and recorded/loopback golden audio. The new production fabric is not a substitute for those engineering tasks.

## 7. Cross-repository reuse

| Repository | Capability used | Boundary retained |
|---|---|---|
| Reaper | Shared generation, quality, self-improvement, VST3 and export contracts | Reaper plans; Ventu executes audio |
| Pytyliki | New C11 offline audio workload budget planner; caller-supplied CPU/memory evidence | No DSP, device probing, thread creation or callback work |
| OPlague | OPLAG static VST3 metadata audit policy and quarantine disposition | No DLL load, plug-in execution or sandbox claim |
| DAK | MIDI admission, audio pipeline limits and bounded neural service limits | Admission contracts only; no driver or Wasm host is implied |
| SAM | Versioned bounded neural-network descriptor | No trained model or inference runtime is claimed |
| Kaskad | Signal/DSP mathematical references and stable catalog identities | Formal reference material is not treated as an executable DSP engine |
| VentuSample | Existing generator, rack, enhancer, mastering, quality gate, Session Studio and export | Native rendering remains owned here |

The other ecosystem repositories contain unrelated OS, UI, documentation, productivity and project-management features. They are not forced into the audio signal path. Cross-repository use occurs through versioned data/ABI contracts rather than private source imports.

## 8. New files in this slice

- integrations/reaper/studio_production_quality_v1.rpr — generation, AI, plug-in, self-improvement, quality and export admission.
- integrations/reaper/studio_production_quality_tests.rpr — positive, negative and boundary conformance fixtures.
- examples/audio-scripts/studio-fatness.vas — executable offline Quantum rack example using existing module IDs.
- examples/production-profiles/east-coast-heavyweight.v1.json — reproducible 93 BPM starting profile.
- schemas/ventusample.production-quality-profile.v1.schema.json — profile contract.
- integrations/reaper validation is added to the native Reaper CI workflow.

The profile is a starting point, not a universal mastering preset. The automated pipeline evaluates source measurements, applies only profile-allowed corrections and blocks non-remediable defects before delivery.
