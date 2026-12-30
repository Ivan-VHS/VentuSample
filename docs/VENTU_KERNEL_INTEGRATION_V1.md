# VentuKernel — unified control plane and feedback v1

**Status:** implemented integration slice in the VentuSample core; full module-by-module migration remains in progress.

## Purpose

VentuKernel is the shared application control point over existing VentuSample domain services. It does not replace the audio engine, generator, workstation or DSP modules. It connects them through the public facade and one bounded event stream.

## Current integration

- `ventu::execute(FacadeRequest)` is compiled into `ventusample_core` and exercised by the unified facade test.
- `VentuKernel::execute` wraps control-plane facade operations with start/completion/failure events.
- The native sample-pack workflow now calls the facade through VentuKernel. The existing worker thread, cancellation token and queued UI progress updates are retained.
- MainWindow log messages publish application events; module events are mirrored back to the UI log/status through a Qt queued invocation.
- `VentuKernel::processWorkstation` provides the same feedback envelope around the existing offline workstation chain.
- An attached `CreativeSession` receives bounded metadata events. Source audio bytes are never copied into its history.

## Feedback contract

The event history is a fixed-size ring of 256 events; observer fan-out is capped at 16 callbacks. Event payloads use a fixed 160-byte detail buffer. Sequence numbers are monotonic. Observers are invoked outside the hub mutex and should remain short, non-blocking and safe to call from a worker thread. Observer context must remain alive until all in-flight publications have returned; unsubscribe prevents future snapshots, but does not cancel a callback already copied for dispatch.

## Real-time boundary

The kernel is a control-plane component and is deliberately not callback-safe. `RenderAudioBlock` and `CaptureInput` are rejected by the wrapper and must continue to use the prepared audio engine directly. Do not publish events, lock the feedback hub, allocate strings, touch files, or call Qt from a real-time callback. Existing atomic `AudioTelemetry` remains the callback-side measurement path.

## Reaper boundary

Reaper remains the optional policy/orchestration peer defined by RPR-FED-005 and `ventusample.offline-render.v2`. VentuSample remains the owner of source bytes, synthesis, DSP, rendering and pack I/O. `Module::Reaper` lets a verified adapter send an admission/dispatch result into the Ventu feedback stream; this change does not add a default Reaper runtime, force a submodule checkout, or move audio execution into Reaper.

## Adoption path

Each module can publish lifecycle, measurement, warning and failure results with `VentuKernel::report`. The first wired paths are the application log, sample-pack facade, facade test surface and offline workstation wrapper. Other subsystems should migrate at their existing public seams, with focused tests and no duplicate engine. This is an incremental integration, not a claim that every source path is already routed through the kernel.
