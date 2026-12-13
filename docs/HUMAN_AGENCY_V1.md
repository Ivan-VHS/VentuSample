# Human Agency — VentuSample Session Layer

The standalone C++20 module in `agency/` applies the user-agency contracts to offline production sessions.

## Implemented

- Revisioned session state, arbitrary retained-revision restore and non-mutating what-if previews.
- Open versioned JSON session-history export.
- Composable action registry with declared inputs/outputs and capability checks.
- Proposal/confirmation for irreversible exports or external actions.
- Adaptive UI profile, deterministic shared values, explanations, notification budget, privacy ledger and scoped expiring context.
- Bounded extension action allowlist.

## Verify

```sh
cmake -S agency -B build-agency -DCMAKE_BUILD_TYPE=Release
cmake --build build-agency --parallel
ctest --test-dir build-agency --output-on-failure
```

## Boundaries

This module does not add real-time audio, cloud sync, sample licensing or a DAW host. It is deterministic session infrastructure for the current offline renderer. A GUI or persistence host must connect it explicitly.
