# VentuSample — System Core

**Canonical graph:** `.architecture/system-core.v1.json`  
**Schema:** `.architecture/system-core.v1.schema.json`  
**Validation:** `python tools/validate_system_core.py`

The manifest contains the migrated 100-item architecture register as ten subsystem-owned requirement groups. Original acceptance, status and evidence data remain attached to their owning modules; this is traceability, not a completion score.

This repository is organized as a domain-owned modular monolith. The composition root coordinates the subsystems below; it does not reimplement their algorithms or absorb responsibilities owned by another project.

## Composition root

`composition` is the sole declared composition entrypoint. Every subsystem must be reachable through its dependency graph; cyclic dependencies are rejected.

## Owned subsystems

### `signal-core`

PCM representation and offline signal-processing primitives.

Sources: `src/ventucore/analog_input_stage.c`, `src/ventucore/analog_input_stage.h`

Verification: `tests/test_ventu_kernel.cpp`
### `generation-pipeline`

Procedural generation, parameter admission and pack quality metrics.

Sources: `automation/reaper/pack_parameter_core.rpr`, `automation/reaper/pack_metrics_v1_core.rpr`

Verification: `automation/reaper/render_quality_metrics_tests.rpr`
### `workstation-facade`

Unified commands, cancellation, progress and bounded observer events.

Sources: `src/ventu_kernel.cpp`, `src/ventu_kernel.hpp`

Verification: `tests/test_ventu_kernel.cpp`
### `delivery-integrity`

Pack metadata, checksums and offline delivery evidence.

Sources: `distribution/industry-delivery-standard-2026.v1.json`

Verification: `tests/test_industry_delivery_standard_2026.py`

## Lifecycle and evidence

Initial state: `cold`. Readiness is granted only after required dependencies complete their own initialization and verification. The validator checks module identity, dependency closure, cycle freedom, lifecycle references and the existence of every declared source and test file.

## Architecture authority

The system-core graph is the active source of subsystem ownership, dependency order, lifecycle and evidence references. Older numbered catalogues and rule registers are historical input, not independent backlogs or completion scores. A future capability belongs in the owning subsystem with a versioned contract and executable verification; it is not added as another top-level checklist item.

## Boundaries

- The composition root orchestrates owned modules; it does not duplicate their domain algorithms.
- Cross-repository capabilities are consumed through versioned contracts and explicit adapters, never shared mutable state.
- A declared capability is not evidence of execution, hardware access, safety, or production readiness.
