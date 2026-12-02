# VentuSample Budget Planner

A deterministic offline C++20 module for bounded UAH allocation plans.

## Boundary

- Public API: `<ventusample/budget_planner.hpp>`
- Build target: `ventusample_budget_planner`
- Implementation: `src/budget_planner.cpp`
- Verification: `tests/test_budget_planner.cpp`

The module depends only on the C++ standard library. It does not depend on
generator internals, DSP, plugin hosting, Reaper integration or Qt.

## Consumers and compatibility

The `ventusample_core` aggregate publicly links the planner to preserve the
existing application and downstream consumer path. The previous
`src/budget_planner.hpp` include remains a compatibility shim. New code should
include the namespaced header and link the standalone target directly when it
only needs budget planning.

The dedicated budget regression executable links to the planner itself, not
to the aggregate audio core.

## Build

```sh
cmake -S . -B build -DVENTU_BUILD_TESTS=ON
cmake --build build --target ventusample_budget_planner ventusample_budget_tests
ctest --test-dir build -R ventusample-budget-planner --output-on-failure
```
