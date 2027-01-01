# VentuSample — Unified Product Composition

**Status:** executable integration baseline. This document distinguishes code that is wired into the native build from architecture that still needs migration.

## One product, explicit owners

VentuSample remains one native music-production product. Its modules are cohesive parts of one application, not separate audio engines.

| Responsibility | Canonical owner | Integration point |
|---|---|---|
| Generation, validation, WAV/MIDI output, pack jobs and DAW commands | ventu::execute | src/facade.hpp, src/facade.cpp |
| Arrangement graph, transport, recording, routing and meters | ventu::daw | src/daw_engine.hpp, target ventusample_daw |
| Offline processor catalogue and transactional effect chain | Audio Workstation | processAudioWorkstationChain in src/audio_workstation.* |
| Creative recipe, source fingerprints, event history and branch merge preview | ventu::session | src/creative_session.* |
| Callback and render telemetry contracts | Diagnostics | src/audio_telemetry.* |
| Native UI | Qt 6 Workstation | src/mainwindow.*, DAW and workstation adapters |
| Optional language/toolchain integration | Reaper adapter | Explicit versioned boundary; no ownership of audio buffers or callbacks |

## Canonical composition

ventusample_daw is the sole build owner of src/daw_engine.cpp. The aggregate ventusample_core links that target and compiles the shared façade; it does not compile another copy of the DAW implementation. This keeps the product composition connected while preserving a Qt-free DAW engine boundary.

The façade is the common typed command/response boundary for the operations it currently exposes. The existing integration test exercises one path across parameter validation, generation, audio measurement, cadence analysis, project editing, engine preparation, transport, meter reads and recording finalization.

The Audio Workstation chain remains the shared offline processor orchestrator. Its selected rack steps, optional stochastic routing, Living Audio Enhancer and mastering run transactionally: caller audio is committed only when all requested stages succeed.

Creative-session history and the DAW arrangement graph remain distinct domain records with distinct responsibilities. They are not falsely described as one serialized object: the next migration step is to connect their lifecycle through explicit adapters and receipts without duplicating either owner.

## Feedback and safety boundaries

- Commands return a structured FacadeResponse with success state, diagnostic message, measurements, validation details or recording/transport results.
- Creative-session changes retain ordered events; branch merges are previewed and report conflicts rather than silently overwriting concurrent edits.
- Audio and render telemetry expose atomic snapshots. Real-time callback work remains bounded and must not call UI, filesystem, network or blocking control-plane services.
- Offline processing and device-driven playback/recording have separate execution policies; they may share domain contracts, not unrestricted execution paths.
- Device enumeration and operating-system permissions belong to the platform adapter. VentuSample owns the audio-domain behavior and DSP.
- Compatibility and optional companion tools exchange explicit contracts; they do not become additional owners of the audio graph or DSP.

## Executable regression gates

scripts/validate_ventu_unifier.py verifies the CMake wiring: a single DAW source owner, façade inclusion in the application core, canonical DAW/telemetry links, and CTest registration of the cross-domain façade test. CTest runs that structural audit when Python is available and builds/runs the C++ façade integration test when native tests are enabled.

A passing wiring audit proves build-graph composition only. It does not certify every UI route, device driver, optional plug-in, full project persistence path or all real-time callback properties. Those remain separate implementation and runtime-evidence gates.
