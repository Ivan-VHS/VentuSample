# VentuSample: core function compression architecture

**Version:** 1.0  
**Status:** target architecture / migration blueprint  
**Target public domain operations:** **20** (within the portfolio standard of 4–40)  
**Primary implementation:** C++20 audio and DAW core with existing C/C# auxiliary components

## 1. Objective and scope

Sample generation, audio analysis/transformation, DAW editing, recording/transport, plugin processing, mastering and delivery.

The objective is to reduce the *public application surface* to 20 stable domain operations. This is not a requirement to delete every small helper or to fuse the whole codebase into one giant function. Internal helpers, algorithms, parsers, data structures and low-level routines remain private to their owning modules. The consolidation removes duplicate entry points, repeated argument validation, scattered orchestration and parallel implementations of the same policy.

This document is an architecture target, not a claim that the full migration is already complete. The current branch's facade work is the first vertical slice:

> Current facade enum already has 26 low-level operations spanning generation, analysis, project editing and audio engine control. The target surface is 20 higher-level workflows; low-level methods remain internal primitives or compatibility adapters.

## 2. Target architecture

```text
CLI / GUI / API / automation / tests
                |
                v
       versioned request adapter
                |
                v
     20 core domain operations
                |
                v
    domain services and subsystem owners
                |
                v
 private helpers / platform drivers / storage
```

The public contract has three levels:

1. **Adapters** translate transport-specific input to a typed request. They do not contain business rules.
2. **Core operations** are the 20 stable domain workflows listed below. Each operation validates its own request and coordinates owners.
3. **Internal services and helpers** retain focused algorithms, state machines and data ownership. They are not exported as application entry points unless a real reuse boundary requires it.

A single dispatcher may route an operation name to the appropriate core workflow, but it must stay a transport/dispatch layer. It must not become the owner of all domain logic.

## 3. Core function catalogue

| # / operation | Responsibility | Existing implementation owners to consolidate behind it |
|---|---|---|
| 1. `create_session()` | create, load and validate a cohesive production session | src/creative_session.cpp; project/session modules |
| 2. `configure_generator()` | validate genre, tempo, key, variation, seed and source sample settings | src/generator.cpp; src/generator.hpp |
| 3. `render_audio()` | render deterministic loops, one-shots and variation assets | src/generator.cpp; src/procedural_instrument.cpp |
| 4. `analyze_audio()` | measure loudness, cadence, spectrum, phase and quality metrics | src/audio_loudness.cpp; src/audio_suite.cpp; analysis modules |
| 5. `transform_audio()` | resample, normalize, trim, process WAV and perform bounded DSP transformations | src/native_dsp/*; resample/WAV modules |
| 6. `manage_samples()` | import, inspect, tag, preserve and resolve sample assets | sample/workbench and asset modules |
| 7. `compose_midi()` | compose/export MIDI events and musical timing | src/midi_export.cpp; musical-time modules |
| 8. `edit_project()` | validate project structure, arrangement and creative identity | src/audio_workstation.cpp; src/arrangement_store.cpp |
| 9. `manage_tracks()` | create/update tracks, routing and track-level processing | src/daw_engine.cpp |
| 10. `manage_takes()` | add/select/comp takes and preserve non-destructive edit history | src/daw_engine.cpp |
| 11. `control_transport()` | prepare/start/stop/seek and render real-time audio blocks | src/daw_engine.cpp |
| 12. `capture_input()` | bounded input capture and recording lifecycle | src/daw_engine.cpp |
| 13. `process_effects()` | process effect chain and report latency/tail accounting | src/plugin_manager.cpp; built-in plugin modules |
| 14. `manage_plugins()` | discover, validate and load plugins under explicit host policy | src/plugin_manager.cpp; src/builtin_plugins.cpp |
| 15. `master_audio()` | mastering, loudness targets and final QC | src/mastering.cpp; mastering validation modules |
| 16. `export_audio()` | write WAV/PCM with metadata, limits and atomic output | WAV export modules |
| 17. `export_midi()` | write validated MIDI files with deterministic event ordering | src/midi_export.cpp |
| 18. `generate_pack()` | build cohesive packs with cancellation, receipts and per-file QC | generatePack implementation in generator modules |
| 19. `validate_project()` | run schema, asset, routing and session-integrity checks | src/project_quality.cpp; project contract tooling |
| 20. `deliver_session()` | produce manifests, checksums and reproducible delivery bundles | pack/export/audit modules |

## 4. Request and response contract

Every adapter must normalize input into the language-native equivalent of this envelope:

```json
{
  "schema": "ventusample.command.v1",
  "request_id": "opaque-correlation-id",
  "operation": "one.of.the.core.operations",
  "idempotency_key": "optional-for-side-effects",
  "deadline_ms": 5000,
  "payload": {}
}
```

Successful response:

```json
{
  "schema": "ventusample.result.v1",
  "request_id": "same-correlation-id",
  "ok": true,
  "result": {},
  "diagnostics": []
}
```

Failure response:

```json
{
  "schema": "ventusample.result.v1",
  "request_id": "same-correlation-id",
  "ok": false,
  "error": {
    "code": "DOMAIN-ERROR-CODE",
    "message": "safe operator-facing explanation",
    "retryable": false
  },
  "diagnostics": []
}
```

Rules:
- Preserve the exact request identifier from input through every response path.
- Validate required fields, ranges, enum values and payload size before dispatch.
- Unknown operations fail closed with a stable error code.
- Side-effecting commands require idempotency or an explicit operation identity.
- Timeouts/cancellation are explicit; no hidden unbounded loops or implicit retries.
- Never serialize secrets, raw credentials or sensitive local payloads into diagnostics.
- Keep schema versions additive; incompatible changes require a new version and a migration window.

## 5. Ownership and dependency rules

- One domain concept has one canonical owner. Other modules call it; they do not reimplement it.
- The facade owns request validation, authorization hand-off, routing, result normalization and correlation IDs.
- Domain services own business invariants and state transitions.
- Platform adapters own OS, filesystem, network, audio-device, GPU or GitHub side effects.
- Data stores own persistence, transactions and provenance.
- Presentation layers do not mutate domain state directly.
- Dependency direction is inward: adapters -> facade -> domain services -> abstractions. Domain services must not depend on CLI/GUI code.
- Avoid circular imports and hidden global state. Pass context, cancellation and clocks explicitly.

## 6. Reliability, security and performance requirements

- **Fail closed:** malformed, unsupported, stale or unauthorized requests are rejected before side effects.
- **Bounded work:** each operation defines input, memory, concurrency and execution-time ceilings.
- **Transactional updates:** validate first, mutate second; partial state must either roll back or produce a recoverable receipt.
- **Determinism:** operations that claim reproducibility receive explicit seeds, configuration and versioned inputs.
- **Concurrency:** shared mutable state is protected by a documented owner; cancellation is cooperative and bounded.
- **Observability:** structured diagnostics include operation, request ID, stable error code and duration, but not secret data.
- **Compatibility:** legacy public functions become thin adapters to the new core operation; do not fork business logic.
- **Supply-chain:** pin toolchains/dependencies where practical and retain hashes for generated or delivered artifacts.

## 7. Migration plan

| Wave | Work | Exit condition |
|---|---|---|
| 0 — inventory | Enumerate exported symbols, CLI commands, GUI handlers, scripts, workflows and external consumers. Classify each as public operation, adapter, internal helper or dead code candidate. | Every discovered entry point has an owner and destination operation; unknown callers are listed. |
| 1 — contracts | Define typed request/response types, error codes, schema version and authorization/cancellation rules for all 20 operations. | Contract tests cover valid, invalid, boundary and unknown-operation inputs. |
| 2 — ownership | Move duplicated validation/orchestration into the canonical service owner. Keep algorithm implementations focused and private. | No duplicate business rule remains in adapters. |
| 3 — facade routing | Implement the 20-operation API and route CLI/GUI/API through it. Keep compatibility wrappers. | Every legacy entry point maps to exactly one core operation. |
| 4 — verification | Add unit, contract, integration, property/fuzz, security and reproducible-build checks. | Relevant CI matrix is green on the exact PR head SHA. |
| 5 — deprecation | Mark wrappers deprecated only after downstream callers move; remove them only in a separately reviewed breaking release. | Deprecation telemetry or repository-wide search confirms no supported consumers remain. |

**Inventory status:** the source-file groupings above are an initial ownership map, not a completed exported-symbol/call-site census. Before declaring compression complete, Wave 0 must enumerate actual exported functions, command handlers, GUI callbacks, scripts and workflow entry points and record each mapping in the symbol-level ledger. Do not infer that every helper in a listed file is already routed through the facade.

## 8. Traceability and acceptance

A migration ledger must be maintained next to this document with these columns:

`legacy_symbol`, `source_path`, `new_operation`, `owner_module`, `adapter_path`, `tests`, `status`, `removal_release`.

No symbol is considered migrated merely because a facade enum value exists. It is migrated only when:
- the original implementation is reachable through the selected operation;
- all callers have been mapped or intentionally retained as compatibility wrappers;
- error and ownership semantics are unchanged or explicitly versioned;
- regression tests cover both the direct service and the facade route.

Project-specific acceptance focus:

No allocation, filesystem I/O or blocking lock in the real-time audio callback; cancellation is checked at bounded work units; exports are atomic and checksummed; generation is deterministic for a fixed seed/config; latency/tail and loudness are reported.

## 9. Definition of done

- [ ] The core public catalogue contains 20 operations — no fewer than 4 and no more than 40.
- [ ] Every exported command, CLI verb and GUI action is mapped to one operation or explicitly designated as an adapter.
- [ ] The function-to-operation traceability ledger is complete for the source inventory.
- [ ] No giant dispatch function contains domain algorithms; dispatch delegates to owner services.
- [ ] Request ID, error code, cancellation, timeout and idempotency contracts are consistent.
- [ ] Compatibility wrappers do not duplicate logic.
- [ ] Unit, contract, integration and relevant security tests pass.
- [ ] Native builds pass on supported operating systems and target architectures.
- [ ] Performance-sensitive paths have operation-specific budgets and benchmark evidence.
- [ ] The exact PR SHA has green required CI; only then may the PR be made ready for review.

---

**Architecture decision:** consolidate public workflows, not implementation detail. The goal is a small, stable domain API with clear ownership — not fewer lines at any cost.
