# VentuSample module boundary

This directory contains the first admitted, compiled internal domain module:
**budget-planner**.

## Budget planner

A deterministic C++20 library for allocating a user-selected UAH limit across six categories. Its value-only API validates candidate state before committing a change. The native dialog keeps its values in memory for the current session; it does not use accounts, network services, or persistent financial profiles.

Build and test through the repository root:

```sh
cmake -S . -B build -DVENTU_BUILD_DESKTOP=OFF -DVENTU_BUILD_TESTS=ON
cmake --build build --target ventusample_budget_planner_tests
ctest --test-dir build -R ventusample-budget-planner --output-on-failure
```

## What this does not claim

The module is a statically linked library, not a dynamic plugin package. No general-purpose module loader or public plugin ABI is implemented. A future module must define a versioned manifest, input/output schema, ownership and lifecycle contract before admission.

Modules require deterministic positive, negative and boundary tests. Executable content from untrusted archives must never be loaded, and a module must not bypass package verification or silently mutate audio-engine state.
