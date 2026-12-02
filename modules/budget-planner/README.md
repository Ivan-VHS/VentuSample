# VentuSample Budget Planner

A deterministic, offline C++20 domain module for fixed-budget allocation plans.

## Boundary

- Public API: `<ventusample/budget_planner.hpp>`
- Build target: `ventusample_budget_planner`
- Implementation: `src/budget_planner.cpp`
- Verification: repository target `ventusample_budget_tests`

The planner uses only the C++ standard library. It does not depend on the audio
renderer, DSP, plugin host, Qt desktop, filesystem services or Reaper bridge.

## Consumers and compatibility

The `ventusample_core` aggregate publicly links the planner library. Existing
consumers therefore retain the symbols when they link the aggregate target.
The previous `src/budget_planner.hpp` include path remains as a compatibility
shim; new code should include `<ventusample/budget_planner.hpp>`.

The budget planner regression executable links directly to the standalone
library, so its verification does not require the audio core.

## Build

```sh
cmake -S . -B build -DVENTU_BUILD_TESTS=ON
cmake --build build --target ventusample_budget_planner ventusample_budget_tests
ctest --test-dir build -R budget-planner --output-on-failure
```
