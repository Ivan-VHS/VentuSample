# VentuSample System Unifier v1

## Purpose

`SystemUnifier` is the single control-plane registry and feedback hub for the VentuSample modular monolith. Its standard catalog registers 44 connected user-facing, internal-library and composition-group modules. It describes the actual workstation composition: project graph, source library, chopping, musical-time/groove, tone generation, processors, routing, analysis, mastering, offline render, export, presets, quality, composition rework and optional companions.

This is a composition boundary, not a second audio engine, dynamic plugin loader, service daemon or replacement for CrateGraph.

## One module catalog

The canonical catalog is returned by `standardModuleCatalog()` and registered once by the workstation. Every module declares its owner, responsibility, dependencies, optionality and initial availability. `validateGraph()` rejects missing dependencies and cycles before the UI advertises a coherent system.

Module health is explicit: `disabled`, `ready`, `busy`, `degraded` or `failed`. An optional integration is marked disabled when its actual runtime is absent; a manifest or source file does not count as runtime availability.

## Feedback contract

All user-facing workstation log messages and module state changes are published through one bounded feedback channel. Subscribers receive a monotonically sequenced event and can unsubscribe or publish another event from inside a callback. Handlers run outside the registry mutex; one failing handler does not prevent fan-out to the rest. A module state change and its sequenced feedback event are committed under the same lock, so the event cannot carry a stale health snapshot.

The event history is capped at 256 entries. Identifiers and event details have explicit size limits. The desktop UI consumes events through Qt's queued invocation mechanism, so background render results never touch widgets directly.

## Audio and execution boundaries

The unifier is control-plane code. Do not call it from an audio callback or place subscriber dispatch in the DSP hot path. Audio callback telemetry remains atomic and callback-safe in `AudioTelemetry`; offline render telemetry and completion are consumed by the workstation control plane.

VentuSample keeps the canonical audio graph, C++20/C11 DSP, deterministic offline render and export behavior. Reaper continues to own shared product policy and orchestration; its optional FFI bridge is shown as available only when the linked Reaper ABI reports a compatible runtime. Pytyliki remains the owner for generic native mechanisms and is not copied into this audio product.

## Verification

`tests/test_system_unifier.cpp` covers the 44-entry catalog, dependency graph validation, missing nodes, cycles, state transitions, feedback fan-out, re-entrant unsubscribe, handler isolation and bounded history. The production build libraries are represented individually; the `dsp-kernels`, `audio-intelligence`, `project-services` and `engine-core` nodes compose those libraries without creating a second implementation. The target is part of the repository's canonical CMake/CTest graph.
