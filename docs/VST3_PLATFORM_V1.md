# Ventu VST3 Platform Contract v1

**Status:** architecture contract / planned implementation. This document does not claim that a VST3 binary, real-time engine, audio-device backend or host certification already exists.

## Product target

VentuSample evolves into two products backed by one audio-processing architecture:

1. **Ventu Studio** — a standalone DAW with multitrack arrangement, audio recording/playback, MIDI, instruments, automation, routing, mixer, analysis and offline export.
2. **Ventu VST3** — a family of native VST 3 instruments and effects loadable by third-party VST3 hosts.

The standalone application and VST3 modules must call the same DSP processors. The VST3 adapter must not fork or reimplement effect algorithms.

## Current baseline and maturity boundary

The current repository documents a C++20 scalar offline renderer, a Qt 6 desktop application, PCM16 WAV I/O, 133 typed DSP module identities over 21 reusable kernels, 19 versioned workflow plugins, and an offline plugin manager. The existing plugin manager discovers metadata and attaches in-memory workflow handlers; it explicitly does not load DLL/SO native code.

The current branch adds a standalone allocation-bounded render callback, project/track model, take switching, record-capture API and generic realtime stereo insert slots with latency/tail reporting. It still does not provide audio-device access, live device recording integration or VST3 module loading/processing. These are future capabilities and must remain marked planned until implemented and tested.

## Target architecture

| Layer | Owns | Must not own |
|---|---|---|
| Ventu Audio Core | format contracts, processor lifecycle, parameter model, state snapshots, buffer views, latency/tail reporting | host-specific UI and device discovery |
| Ventu DSP Runtime | bounded real-time processing, scalar reference kernels, optional measured SIMD backends | project editing and file dialogs |
| Reaper Musical Graph | typed tracks, buses, routing, automation, MIDI/event scheduling, graph validation | sample-level kernel implementation |
| Pytyliki Audio Primitives | portable low-level numeric kernels and analysis primitives through explicit C ABI contracts | DAW project policy and VST3 host callbacks |
| VST3 Adapter | Steinberg VST3 interfaces, component/controller factories, host bus mapping, parameter queues, state I/O | DSP algorithm ownership |
| Ventu Studio | timeline, recording workflow, device setup, mixer and editor UX | real-time DSP implementation |
| Offline Renderer | deterministic export using the same processor graph and scalar reference behavior | assumptions about live host timing |

The standalone app and VST3 modules must share a stable, versioned processor ABI. Cross-repository contracts must be explicit; a missing optional Reaper or Pytyliki integration must not make the basic plugin fail to load.

## Real-time processing contract

A processor's audio callback must be bounded and predictable:

- no heap allocation, deallocation, filesystem access, logging I/O, network access, UI calls, mutex waits, blocking waits or dynamic library loading on the audio thread;
- no unbounded loops, unbounded queues or unbounded graph traversal;
- all scratch buffers, delay lines, FFT plans and maximum block/channel capacities are prepared before processing;
- reject or safely handle unsupported sample rates, channel layouts, precision and block sizes;
- preserve input/output buffer ownership and never retain host-owned block pointers after the callback;
- expose reported latency and tail length; latency-changing configuration is applied outside the active callback;
- parameter changes arrive through bounded, timestamped events and are applied sample-accurately where the host supplies offsets;
- processor state is prepared off-thread and swapped at a safe processing boundary without blocking;
- denormal handling, NaN/Inf policy, clipping behavior and reset semantics are documented per processor;
- deterministic scalar reference paths are the correctness oracle for optimized paths.

No claim of hard real-time safety is permitted until callback-path audit, stress tests, allocation instrumentation and supported-host tests exist.

## VST3 module contract

Each exported module is a VST3 plug-in class with:

- stable vendor, class ID, plugin ID, version and category metadata;
- a VST3 audio component and edit controller with a documented parameter contract;
- explicit audio input/output bus arrangements and optional sidechain buses;
- mono/stereo layouts at minimum where meaningful; unsupported layouts are rejected cleanly;
- float32 processing first; float64 support only when a processor has a tested implementation;
- sample-accurate parameter queues and host automation support;
- host transport context consumption only for processors that declare a transport dependency;
- state serialization with schema version, bounded input size, validation and backward-compatibility rules;
- program/preset support where applicable;
- explicit latency, tail, silence, bypass and processing-state behavior;
- stable parameter IDs that do not change when labels or UI layout change;
- editor UI optional: audio processing must work when the host does not open an editor.

Instrument modules additionally declare event/MIDI input, note expression support where implemented, voice limits, note-off behavior, and bounded voice allocation. Effect modules must not advertise instrument capabilities.

## First plugin product families

Ship a small verified set first, then expand the catalog. Candidate families:

- **Luci EQ** — parametric equalizer;
- **Reaper Compressor** — dynamics processor;
- **NUN Limiter** — peak limiter;
- **Hellduck Transient** — transient shaper;
- **Fragile-Baby DeEsser** — sibilance control;
- **CO Multiband** — multiband dynamics;
- **9circ Phase** — phase and correlation tools;
- **Klipot Reverb** — algorithmic reverb;
- **BlopScore Delay** — tempo-aware delay;
- **Jungelist Stereo** — stereo field processor;
- **ReaperCripple Saturator** — saturation;
- **Hellduck Distortion** — distortion;
- **Luci Chorus** — modulation;
- **CO Modulator** — modulation utility;
- **Ventu Analyzer** — meters and spectrum diagnostics.

These are a proposed product catalog, not a claim that every item is already a distinct algorithm. Each processor is implemented and qualified independently. Existing names/identities must be reconciled with the current plugin catalogue before assigning permanent VST3 class IDs.

## Shared parameter and state model

- Every parameter has a stable numeric ID, typed unit, normalized range, default, step/enum metadata, display conversion, automation policy and version.
- UI labels are not identifiers.
- Host automation is authoritative during processing; UI edits submit parameter changes through the same queue.
- State snapshots are immutable values prepared off the audio thread.
- State load is transactional: validate the complete payload before publishing any parameter changes.
- Unknown optional fields may be ignored only where the schema explicitly permits it; unknown required versions fail clearly.
- Presets use the same versioned state representation as host project state.

## SDK and build integration

Use the official Steinberg VST 3 SDK as an optional, explicitly supplied build dependency. The SDK is available from https://github.com/steinbergmedia/vst3sdk and is MIT-licensed in its repository metadata.

- No configure-time network download, implicit SDK cloning or hidden dependency installation.
- CMake option `VENTU_BUILD_VST3` defaults OFF.
- When enabled, require an explicit `VST3_SDK_ROOT` and validate the expected SDK layout/version.
- Build VST3 targets only when the SDK is present; core/offline tests remain buildable without it.
- Pin and record the SDK revision used by CI/release builds.
- Follow the SDK's licensing and trademark requirements; do not imply Steinberg endorsement.
- Produce platform-appropriate VST3 bundles and install to a user-selected plugin directory; never write to system plugin locations without explicit user action.

Initial supported build targets should be Windows x64 and macOS universal only after CI toolchains are available; Linux support is a separate verified target. Do not advertise a platform based only on successful compilation of the core library.

## Testing and qualification gates

1. **DSP unit tests:** numeric fixtures, impulse/step/sine/noise inputs, boundary values, NaN/Inf, silence and channel-layout cases.
2. **Realtime audit:** callback allocation guard, lock/blocking guard, bounded queue tests, maximum block/channel stress.
3. **VST3 contract tests:** factory discovery, class IDs, bus arrangements, parameter metadata, automation queues, state round-trip and malformed-state rejection.
4. **Host integration:** load, instantiate, process, automate, save/reopen, bypass and remove in supported hosts.
5. **Differential tests:** offline and VST3 adapter produce equivalent output within documented floating-point tolerances for identical processor state and input.
6. **Performance:** callback budget, worst-case processing time, CPU and memory measurements on declared reference hardware.
7. **Release packaging:** bundle structure, architecture, signing/notarization where applicable, SDK/license notices and clean-install tests.

A plugin is marked `implemented` only after the relevant build, contract, DSP and host gates pass. A compiled bundle alone is not host compatibility evidence.

## Delivery sequence

- **VST3-01:** shared processor ABI and realtime-safe buffer/parameter contracts.
- **VST3-02:** realtime processing runtime with allocation-free test harness.
- **VST3-03:** SDK integration and one minimal pass-through VST3 effect.
- **VST3-04:** one production effect (Luci EQ) with automation and state.
- **VST3-05:** host compatibility matrix and installer/package layout.
- **VST3-06:** additional effects, one isolated processor PR per algorithm.
- **DAW-01:** audio-device abstraction and real-time standalone playback.
- **DAW-02:** multitrack timeline, recording, MIDI and automation.
- **DAW-03:** mixer, buses, sidechains, instruments and mastering workflow.

Each delivery is a separate reviewable PR with its own branch, tests, docs, dependency evidence and acceptance criteria. No PR should mark future phases complete merely because an interface or catalog entry exists.
