# VentuSample module boundary

This directory is the home for independently testable native product modules. A module may be a statically linked product capability without implementing a dynamic plugin loader or a third-party executable-code ABI.

## Implemented modules

### Budget planner

- Target: `ventusample_budget_planner`
- Public API: `modules/budget-planner/include/ventusample/budget_planner.hpp`
- Implementation: `modules/budget-planner/src/budget_planner.cpp`
- Verification: `tests/test_budget_planner.cpp`, registered as `ventusample-budget-planner` when `VENTU_BUILD_TESTS=ON`
- Responsibilities: bounded UAH allocation plans, named starter scenarios, safe scenario replacement and explicit over-budget reporting.
- Desktop adapter: `src/budget_planner_dialog.cpp`; it is a Qt UI adapter over the same native module contract.

The budget planner is statically linked into the desktop app. It does not load executable content and does not access the audio engine.

## Admission requirements

Before adding another module, define its versioned manifest where serialization or external interchange is required, input/output schema, ownership and lifecycle contract. A module must not load executable content from untrusted archives, bypass package verification, or silently change audio-engine state.

Every module must include deterministic positive, negative and boundary tests, plus a reproducible test seed where randomized behavior is used. A module is not release-ready until its native/managed integration and packaging checks pass.
