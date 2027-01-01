# VentuSample integration unifier

**Status:** implemented control-plane foundation; module-by-module adoption remains incremental.

## Purpose

The unifier gives the existing VentuSample modular monolith one shared component registry, dependency graph, command entry point and feedback stream. It composes the existing audio facade; it does not create another generator, session model, DSP stack or runtime.

## Canonical ownership

The existing product architecture remains authoritative:

- Crate/session owns the project, source references, seeds, presets and session state.
- Source/Chop owns bounded import and non-destructive slicing.
- Pocket owns tempo, meter, groove and deterministic variation.
- Tone owns synthesis and sound processing.
- Arrangement owns musical structure and clip placement.
- Route Graph owns buses, effects, cycle admission and latency accounting.
- Print owns deterministic offline render and export.
- Meter/Receipt owns measurements, provenance and output evidence.
- Desktop, CLI and optional integrations are adapters over those domain services.

These are ownership boundaries, not a demand to split the product into separate processes or libraries. The unifier registers their runtime participants and carries control-plane outcomes between them.

## Runtime contract

`ventu::VentuUnifier` provides:

1. A bounded registry of up to 64 components. Each descriptor has a stable ID, version and up to 16 dependencies.
2. Explicit component states: Starting, Ready, Degraded and Offline. A component cannot enter Ready while one of its direct dependencies is missing or not Ready.
3. Dependency inspection and cycle/missing-dependency diagnostics through `validateGraph()`.
4. Up to 128 component subscriptions to one broadcast stream. Each published event is delivered to every current subscriber, including the source component when it is subscribed.
5. Event sequence numbers and caller-supplied correlation IDs so a UI, renderer, meter or adapter can associate start/result/feedback messages with one operation.
6. A normalized command path through the existing `ventu::execute(FacadeRequest)` facade. It emits OperationStarted followed by OperationSucceeded or OperationFailed.
7. Delivery counters and isolated callback failures. A throwing observer does not prevent other observers from receiving the event.

Identifiers are limited to 96 ASCII bytes, component versions to 32 bytes, operation names to 96 bytes and event messages to 4096 bytes. Callbacks execute synchronously on the thread that publishes the event, outside the registry lock. They may publish follow-up feedback without holding the registry mutex. Concurrent publishers may execute callbacks concurrently; consumers that need serialized work must marshal events to their own bounded control queue.

## Audio-thread boundary

This is a control-plane bus, not an audio callback facility. `RenderAudioBlock` and `CaptureInput` are rejected by `executeIntegrated()`; real-time processing continues through the direct audio-engine path and existing bounded audio queues. Do not invoke registration, subscription, publication, facade dispatch, logging, file I/O or UI work from a real-time callback.

Offline rendering remains deterministic and local. Reaper's pinned RPR-FED-005 contract remains the cross-domain admission/orchestration boundary; it does not own VentuSample audio buffers, DSP or device callbacks.

## Build and tests

The root CMake target `ventusample_core` now compiles the existing facade and the unifier. The build registers:

- `ventusample-facade`: regression tests for the already-existing single facade.
- `ventusample-control-plane-unifier`: all-to-all delivery, callback isolation, dependency validation, cycle detection, command feedback and real-time bypass tests.

## Adoption state

The shared registry and event transport are implemented and build-integrated. Existing subsystems are not automatically subscribed merely because they are present in the source tree. Each producer/consumer must be registered at its lifecycle boundary and adopt the versioned event topics deliberately. This staged adoption prevents hidden global state, synchronous UI re-entry and audio-thread blocking. The module map tracks the new core files and tests; broader call-graph consolidation and the four-stage resolve/plan/execute/commit source refactor remain separate work.
