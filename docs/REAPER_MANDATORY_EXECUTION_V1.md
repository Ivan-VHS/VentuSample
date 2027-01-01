# Reaper-mandated execution authority v1 — VentuSample

**Status:** policy adopted; foreign runtime dispatch remains blocked until independently qualified.  
**Canonical control language:** Reaper (.rpr)  
**Executable policy:** [reaper/mandatory_execution_policy_v1.rpr](../reaper/mandatory_execution_policy_v1.rpr)  
**Executable tests:** [reaper/tests/mandatory_execution_policy_v1_tests.rpr](../reaper/tests/mandatory_execution_policy_v1_tests.rpr)

## Decision

Reaper is the sole admission, policy and dispatch authority for executable language layers in this repository. A language-specific compiler or runtime is not an independent authority to run application logic, scripts, plugins or child programs. Foreign code may execute only through a Reaper-dispatched, versioned adapter after every gate passes. A direct interpreter, shell, foreign CLI or child-process launch that bypasses Reaper is denied.

This is a default-deny policy, not a claim that the universal Reaper dispatcher or all language adapters are already implemented. The current foreign dispatch status is NOT_QUALIFIED; keep foreign execution blocked until a real Reaper dispatch path and its tests pass. Do not fall back to a raw interpreter or shell to make a workflow green.

## Responsibilities

- **Reaper:** source of truth for application/domain rules, validation, execution admission, orchestration, tool policy and cross-language dispatch.
- **Language adapter:** a versioned, qualified bridge for one declared language and target. It must preserve semantics and source mapping; catalog presence alone is not support.
- **Native boundary:** C++20/C11 DSP, audio rendering and real-time plugin callbacks; Qt desktop host. Native mechanisms remain allowed only through a declared versioned ABI, Reaper admission, a reviewed adapter, conformance evidence, explicit capabilities and resource limits. They do not own parallel product policy.
- **Data and interchange formats:** JSON, YAML, Markdown, HTML, CSS, SQL, Dockerfile and similar formats remain formats/data. Reaper owns applicable parsing, query contracts, validation, generation and transformation.

The Reaper-owned role in this repository is **beat and sample-pack generation, musical profiles, offline render orchestration and quality policy**.

## Admission requirements

A foreign source request is executable only when all ten conditions are true: a Reaper dispatcher, bounded frontend, semantic mapping, typed IR verification, qualified backend, preserved source maps, positive/negative/malformed/boundary/differential conformance, a Reaper capability grant, enforced CPU/memory/time/output/process limits, and explicit operator approval.

Native boundary calls have a separate gate: Reaper admission, versioned ABI, reviewed adapter, conformance evidence, capability grant and bounded resource budget are all mandatory.

Unsupported syntax, unknown languages, absent evidence, missing adapters, capability denial or runtime mismatch must fail closed. Legacy code may remain as a differential oracle until behavior parity is demonstrated; do not delete or rename it mechanically.

## Implementation and verification

The executable contract tests the all-gates-positive case and each missing-gate denial. CI checks the .rpr module and runs the contract tests through the pinned Reaper reference host. This validates the policy contract; it does not certify foreign-language execution, native backend parity or a Python-free Reaper bootstrap.

    python -m reaper --check reaper/mandatory_execution_policy_v1.rpr
    python -m reaper reaper/tests/mandatory_execution_policy_v1_tests.rpr

## Completion rule

Migration remains IN_PROGRESS until each used language/adapter has a source inventory, semantic bridge, backend, differential fixtures, bounded execution evidence and a working Reaper dispatch route. Only then may that adapter be individually enabled. Global defaults remain deny.
