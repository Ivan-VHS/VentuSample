# VentuSample Budget Planner

A small, deterministic C++20 planning module for allocating an integer UAH budget across six named categories.

## Public contract

- Header: `<ventusample/budget_planner.hpp>`
- Namespace: `ventu::budget`
- Target: `VentuSample::BudgetPlanner`
- Amounts are integer UAH; the module does not handle currency conversion, banking data, transactions or financial recommendations.
- A plan can remain valid while over budget. The negative `remainingUah` and `withinBudget == false` values make the deficit explicit instead of silently clipping allocations.
- Applying a scenario validates a candidate copy before replacing the caller's plan.

## Build and test

The root VentuSample build includes this module automatically:

```sh
cmake -S . -B build -DVENTU_BUILD_TESTS=ON -DVENTU_BUILD_DESKTOP=OFF
cmake --build build --parallel
ctest --test-dir build --output-on-failure
```

The independent module target is `VentuSample::BudgetPlanner`.
