# VentuSample unified offline pipeline

**Status:** first end-to-end render-to-WAV vertical slice implemented; full workstation graph convergence remains in progress.

## One product, one audio authority

VentuSample remains a modular monolith, not a single giant translation unit. The C11 DSP, C++20 generator/DAW graph, Qt workstation, optional C# composer and external adapters keep their separate responsibilities. They share the Ventu-owned audio-domain contracts and are composed by the root CMake graph.

The first executable unifier reuses the existing generator, WAV writer and render telemetry. It does not introduce a second renderer or a parallel session graph.

## Four-stage contract

| Stage | Entry point | Responsibility | Side effects |
|---|---|---|---|
| Resolve | `Unifier::resolve` | Validate generation parameters, variation, source audio and output destination. | Allocates an operation identity and starts control-plane telemetry. |
| Plan | `Unifier::plan` | Produce an immutable value plan from validated inputs. | No audio/file mutation; emits an observational event. |
| Execute | `Unifier::execute` | Call the canonical seeded `render()` implementation and measure the resulting buffer. | Allocates the offline render buffer. |
| Commit | `Unifier::commit` | Export through the existing `writeWave()` path and return a typed receipt. | Writes the output WAV and closes render telemetry. |

`renderToWave()` runs the four stages in order. Each intermediate stage is also public so a workstation, CLI or adapter can inspect and coordinate a step without duplicating the domain algorithm.

The request holds an immutable shared source buffer. It does not copy large imported media when a caller already owns a stable asset. The result and receipt carry the same operation identity; commit rejects a result from a different plan.

## Feedback between components

`FeedbackBus` supports multiple listeners for stage events. It copies listeners while holding its mutex and invokes them after releasing the lock. One broken UI/telemetry listener is counted in `DeliveryReport` and does not cancel a render or prevent other listeners from receiving the event.

Events are control-plane notifications and are deliberately separate from callback telemetry. Never publish events, allocate, lock the bus, touch files or call Qt from a real-time audio callback. The existing `AudioTelemetry` remains the callback-safe atomic metrics owner; `RenderTelemetry` is used for offline render progress and completion.

## Integration boundaries

- `ventusample_core` owns the unified pipeline and depends on the separately built `ventusample_daw` target; the DAW engine source is compiled once.
- C11 DSP remains a native leaf library. The pipeline calls the existing C++20 generator rather than copying DSP code.
- Qt is a presentation adapter. It can subscribe to feedback and call the unifier, but is not a dependency of the pipeline.
- The optional C# music engine remains an offline companion and must exchange versioned data; it is not silently embedded as a second audio authority.
- Reaper may validate/orchestrate versioned offline requests through its existing bridge. VentuSample continues to own graph semantics, sample data, DSP and final rendering.
- Arrangement-package and DAW project types remain distinct until a migration includes format compatibility and old/new parity evidence. This change does not claim to have merged their persisted formats.

## Verification

Portable verification:

```sh
cmake --preset portable-release
cmake --build --preset portable-release --parallel 2
ctest --preset portable-release --output-on-failure
```

Focused test: `ventusample-unified-pipeline`. It covers listener fan-out and failure isolation, validation rejection, stage diagnostics, end-to-end WAV commit, monotonic feedback sequence and byte-for-byte repeatability for identical seeded input.

This slice is not a claim that project save/load, crash recovery, undo/redo, automation editing, MIDI UI, VST editor persistence or every legacy façade operation is complete. Those need separate vertical slices and compatibility tests.
