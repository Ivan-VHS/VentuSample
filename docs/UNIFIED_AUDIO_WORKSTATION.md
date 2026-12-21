# Unified Ventu Audio Workstation

The workstation is the common offline processing surface for the audio systems that share the same sample-buffer contract.

## Unified catalogue

| Engine | Modules | Ownership |
|---|---:|---|
| Quantum Audio Engine | 133 | `src/quantum_audio.cpp` |
| Ventu Audio Suite | 66 | `src/audio_suite.cpp` |
| Live Humanizer | 133 | `src/live_humanizer.cpp` |
| **Unified rack** | **332** | `src/audio_workstation.cpp` |

Stable keys are namespaced (`quantum:<id>`, `suite:<id>`, `humanizer:<id>`) so duplicate short IDs or similar display names cannot collide. Each engine keeps its native parameter scales and DSP implementation; the rack does not flatten different algorithms into a generic effect or rename their controls.

## Shared processing route

```text
WAV / generated AudioBuffer
        |
        v
Unified rack (Quantum / Audio Suite / Humanizer)
        |
        +--> optional Stochastic Router (Audio Suite pool)
        |
        +--> optional Living Audio Enhancer
        |
        +--> optional linked-channel Mastering / true-peak guard
        |
        v
Audio diagnostics / integrated loudness / stereo evidence
        |
        v
new local WAV export
```

The route uses the native APIs. Adapters bridge the interleaved `AudioBuffer` and the stereo `AudioSuiteBuffer` used by the Audio Suite, Stochastic Router and Humanizer. Generator output and VAS plans can feed the same `AudioBuffer` route; MIDI/event metadata remains attached rather than being converted into fake audio plug-ins. Mono input is expanded to dual mono for these processors and folded back to mono after each stage. Musical event and MIDI metadata remain on the original AudioBuffer object while sample data is processed.

All selected rack modules and optional post stages render to a private candidate buffer. The caller's source buffer is replaced only after every stage validates and succeeds. Stochastic plan generation is seeded and bounded. Source files are never overwritten by the desktop export flow.

## Desktop

Open **Extensions and Resources → Ventu Unified Audio Workstation**. The rack lists all 332 modules in one searchable catalogue, lets users build a mixed-engine chain, and includes one WAV import/export path. Optional toggles expose Stochastic Router, Living Audio Enhancer and mastering as final stages. Existing specialist dialogs and APIs remain available for compatibility, but the unified workstation is now the main entry point.

## Reaper and scripts

Reaper remains the language/orchestration and contract-validation layer; it does not run DSP in a real-time callback. The versioned Reaper audit validates the combined catalogue contract and the engine namespaces. Existing `.vas` audio scripts retain their established Quantum Audio v1 semantics; the new native workstation API is the common target for future script frontends.

## Boundaries

This is an offline audio workstation, not a VST3/AU/JSFX host or a live device callback. Quantum, Audio Suite and Live Humanizer still use their documented deterministic model variants. MIDI generation/export, sample-pack synthesis, audio playback, analysis and project/session authoring remain separate domain services that feed or consume the shared audio buffer; they are not forced into one DSP kernel.
