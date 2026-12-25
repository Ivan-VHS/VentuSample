# Reaper generation and quality assistant integration v1

**Consumer:** VentuSample  
**Policy/model owner:** Reaper  
**Audio/DSP/render owner:** VentuSample  
**Interchange:** versioned Reaper contracts; no audio is sent to Reaper

## Added artifacts

- integrations/reaper/generation_quality_assistant_adapter_v1.rpr — adapter from approved Reaper suggestions into a VentuSample generator-control profile.
- integrations/reaper/generation_quality_assistant_v1.rpr — cross-repository policy fixture for approval and quality-gate admission.
- examples/audio-scripts/neo-dipset-heavyweight.vas — a static offline rack using existing Quantum, Audio Suite and Humanizer modules.

The adapter maps normalized creative controls to generator percentages but does not invoke the renderer. The producer must explicitly approve a proposed profile. The VAS script is editable and is not automatically rewritten from model output.

## Signal quality contract

The quality advisor consumes a measured summary with:

- sample peak, clipping count and crest factor;
- DC offset and stereo correlation;
- true peak from a Ventu mastering report;
- an optional, versioned Pytyliki EBU R128 integrated-loudness report.

Delivery thresholds, loudness target and crest/correlation preferences are supplied by the project/session. No single LUFS value is treated as universal. A gain estimate is capped by measured true-peak headroom, marked advisory, and requires a new render and remeasurement.

Existing VentuSample APIs remain the processors: AudioWorkstation, Living Audio Enhancer, mastering, stereo-phase analysis, diagnostics, loudness analysis, stochastic routing and export. The Reaper advisor does not run on the audio callback and cannot mutate sample buffers.

## Processor chain example

The new VAS rack combines already-catalogued modules from the three existing processor families:

1. Quantum: Strange Quark and Pion Punch for controlled colour and transient focus.
2. Audio Suite: Tape Saturator Pro for harmonic density.
3. Humanizer: Microswing for timing variation.
4. Quantum: Coherence Meter as the final analysis stage.

The source uses only module IDs and parameter fields already exercised by the existing Ventu Audio Script v1 test corpus. It is a starting rack, not a claim that one preset is optimal for every source or genre.

## DAW and plugin status

VentuSample already has the bounded DAW v1 engine, audio-device input/output, playback and recording, track/bus routing, automation, offline bounce, and an optional VST3 effect host built against the official Steinberg SDK. This integration does not add VST3 instrument/MIDI hosting, editor embedding, plugin-state recall, multi-bus host support or automatic delay compensation. The VST3 SDK remains an explicit local build dependency.

## Verification and limitations

The integration workflow checks and runs the Reaper adapter with the pinned Reaper source through both the reference interpreter and bytecode VM. It also builds the existing Ventu Audio Script test target, preserving the DSP implementation boundary.

The VAS example is a new source preset using already-tested module IDs and parameter shapes. The existing audio-script test executable covers the parser and unified execution API, but this workflow does not yet parse this exact example file from disk. Actual PCM improvement still requires rendering representative fixtures, measuring them against a named delivery policy, comparing the output with a baseline and listening to the result.
