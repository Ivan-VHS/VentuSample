# Ventu DAK DSP Execution Profile v1

**Profile:** `ventu.dak-dsp/v1`  
**Status:** proposed DAK integration profile; the current renderer remains offline  
**Current implementation:** C++20 workstation/core with a separate C11 DSP layer  
**Execution owner:** DAK AudioSubsys for admission/device lifetime; Ventu for signal processing

## 1. Purpose and boundary

Ventu supplies the audio-domain computation layer for DAK. It owns sound generation, bounded DSP graphs, resampling, mixing, measurement and deterministic audio transformations.

Ventu does not own:
- kernel privilege, boot, memory management, process scheduling or syscall entry;
- audio-device discovery, physical MMIO, DMA mappings, interrupt registration or clock programming;
- system-service policy, user capabilities or device permissions;
- arbitrary operating-system calls from a processing callback.

Those mechanisms belong to DAK/Pytyliki. Reaper describes and validates the requested audio profile. The AudioSubsys service admits streams and supplies buffers. Ventu transforms only the buffers it receives.

The existing VentuSample engine is an offline workstation. This profile does not convert it into a real-time engine or claim that its Qt/C++20 host is part of the DAK kernel.

## 2. Current implementation boundary

| Capability | Current state | DAK consequence |
|---|---|---|
| Seeded generation and bounded PCM16 WAV workflow | Implemented offline | Suitable for asset-authoring and offline render workflows |
| C11 Sound Truth DSP duties | Implemented offline | Reusable algorithmic base after ABI and callback-safety audit |
| Ordered transactional processing | Implemented offline | Transactional semantics can inform render jobs; callback path needs a separate contract |
| Stochastic routing and DSP graphs | Implemented offline | Graph validation and deterministic plans are reusable; allocation/routing must be prepared before callback execution |
| Audio-device capture/playback | Not shipped | Pytyliki/DAK device backend remains required |
| Real-time callback, hard deadline and DMA ring integration | Not shipped | This profile is a design target only |
| VST/AU host and kernel audio driver | Not shipped | Not implied by this document |

Offline support must remain available even if the real-time profile is never implemented.

## 3. DAK audio ownership

```text
Reaper
  audio-session policy, stream request, capability and resource budget
      |
      v
DAK AudioSubsys
  admission, service lifetime, format/rate/period negotiation
      |
      +----------------------+
      |                      |
      v                      v
Pytyliki device backend      Ventu DSP plan
  clock, DMA, IRQ, ring        typed graph, kernels,
  ownership, wakeup             state and block limits
      |                      |
      +----------+-----------+
                 v
           bounded audio period
                 |
                 v
          output buffer + evidence
```

The callback never calls Reaper, opens files, allocates memory, logs formatted text, waits on a lock or submits a syscall. Control-plane work occurs before stream activation or after stream stop.

## 4. Stream contract

A DAK stream descriptor must specify:

- contract and ABI version;
- direction: capture, playback or loopback;
- sample rate and clock identity;
- channel count and channel layout;
- sample representation and interleaving;
- frames per period and maximum queued periods;
- maximum graph nodes, edges and state bytes;
- maximum per-period execution budget;
- declared worst-case latency;
- buffer ownership and completion rule;
- error, reset, xrun and stop behavior.

The initial DAK qualification targets are 48 kHz and 96 kHz. Other rates require an explicit resampling stage and a matching clock/latency budget. The internal processing format is planar or interleaved float32 only when the selected backend declares it; PCM16 remains an interchange/export format, not an implicit callback format.

No field may be inferred from the host desktop's audio configuration. The AudioSubsys service passes a fully negotiated descriptor.

## 5. Typed DSP graph

A graph is a versioned directed graph whose edges connect compatible typed ports. Each node declares:

| Field | Meaning |
|---|---|
| `node_id` | Stable identity within one graph |
| `kernel_id` | Versioned DSP operation identity |
| `input_ports` / `output_ports` | Sample type, channel layout and rate domain |
| `parameters` | Validated finite values with units and bounds |
| `state_bytes` | Maximum persistent state required |
| `latency_frames` | Declared algorithmic latency |
| `cost_class` | Verified execution-cost class for the target |
| `reset_policy` | Reset and discontinuity behavior |
| `failure_policy` | Reject, bypass or fail-silent behavior |

The graph is acyclic after removing only explicitly declared delayed-feedback edges. A feedback edge must cross a delay of at least one complete frame and have finite state. Zero-delay cycles are invalid.

Graph preparation performs:
1. schema/version validation;
2. port type, rate and channel compatibility checks;
3. node and edge count bounds;
4. parameter range and finite-value checks;
5. cycle and feedback-delay validation;
6. topological ordering;
7. state-size and scratch-size calculation;
8. latency and block-cost estimation;
9. buffer preallocation and kernel selection;
10. immutable plan sealing before activation.

A prepared graph is immutable while a callback uses it. Reconfiguration creates a new plan and switches only at an explicit safe boundary.

## 6. Callback-safety rules

The future real-time profile imposes a strict rule set. The callback must not:

- allocate or free memory;
- acquire a blocking mutex, wait on a condition variable or perform a blocking atomic loop;
- access filesystem, network, GUI, process creation or system configuration;
- call a Reaper interpreter, compiler, allocator or policy evaluator;
- format strings, serialize JSON or write ordinary logs;
- discover CPU features, load plugins or construct a graph;
- perform unbounded loops, recursion, dynamic dispatch with unbounded cost or unbounded graph traversal;
- retain pointers after the period completes.

All memory, node state, event storage and scratch buffers are provisioned during stream preparation. Every kernel declares a maximum number of operations for one block or a measured target-specific cost certificate. The callback uses only operations permitted by the selected execution profile.

If the implementation cannot establish a bounded execution cost, it remains an offline-only kernel.

## 7. Numerical behavior

The profile standardizes:
- finite input and parameter validation at the control boundary;
- explicit NaN/Infinity handling;
- defined denormal/flush policy per target;
- explicit rounding and saturation behavior for integer conversions;
- no hidden clipping before the final output stage;
- channel order and interleaving semantics;
- deterministic seed/state evolution for seeded operations;
- documented floating-point contraction/FMA behavior when bitwise replay is claimed.

Bitwise-identical output across architectures is a separate guarantee and must not be inferred from equal seeds. A backend must declare whether it promises bitwise identity, bounded numerical error or only perceptual/metric equivalence.

## 8. Resampling, latency and feedback

Resampling is an explicit graph node with:
- source and destination rates;
- filter family and version;
- anti-alias cutoff;
- filter state and group delay;
- maximum input/output frames per period;
- edge behavior at discontinuity and stream start/stop.

Each node declares intrinsic latency. The graph planner propagates latency along every path and either inserts explicit compensation or rejects incompatible parallel paths. Hidden latency is forbidden.

Feedback is allowed only with an explicit delay state, a declared maximum feedback coefficient and a stability policy. The graph verifier must reject invalid parameters before activation. An offline-only algorithm may use a wider parameter range than the real-time profile.

## 9. SIMD and CPU dispatch

Pytyliki supplies a versioned CPU execution profile that distinguishes detected features from features whose register state is enabled and preserved by the OS.

Ventu may select a scalar or vector kernel only during graph preparation. The decision is based on the negotiated DAK target, usable ISA state, alignment, buffer size and kernel availability. The callback does not run CPUID or change XSTATE.

Every vector implementation must:
- declare exact ISA and XSTATE requirements;
- have a scalar fallback;
- define alignment and tail handling;
- pass scalar-vs-vector differential tests;
- avoid reading or writing outside the declared buffer;
- expose a stable kernel version in render evidence.

## 10. Failure, xrun and lifecycle semantics

The stream lifecycle is:

```text
unconfigured
 -> negotiated
 -> prepared
 -> active
 -> quiescing
 -> stopped
```

Errors move the stream to a declared degraded or failed state. A plan cannot return to active after release without a fresh preparation step.

For a callback failure, the output policy must be deterministic: write bounded silence or a predeclared safe bypass, increment a preallocated error counter, and return without blocking. The AudioSubsys service handles recovery outside the callback.

The evidence record contains stream ID, graph version, period sequence, frame count, timing source, execution duration, deadline budget, xrun counters and final status. The callback updates fixed-size counters only; serialization and export happen later.

## 11. Reaper control contract

Reaper describes:
- stream purpose and user-visible policy;
- requested rate/channel/latency profile;
- maximum CPU/memory budget;
- allowed DSP kernel identities;
- consent and lifecycle rules;
- start/stop/reconfigure intent.

Reaper does not provide a callback pointer, raw DMA address, MMIO region, arbitrary code blob or direct device command. DAK AudioSubsys validates the policy against current service state and capabilities.

The graph itself is a versioned data contract. Its parser/validator must reject unknown critical kernel IDs and incompatible graph versions. It does not evaluate arbitrary Reaper or C++ source.

## 12. Tests and acceptance

| Test family | Required proof |
|---|---|
| Graph validity | Type mismatch, bad edge, cycle, feedback delay and node/edge bound rejection |
| Parameters | NaN/Infinity, overflow, invalid range and unit mismatch |
| Allocation | Prepared state has fixed capacity; callback performs no allocation |
| Numerical | Scalar reference, vector differential, denormal and clipping tests |
| Timing | Worst-case block budget, deadline miss and xrun accounting on named hardware |
| Lifecycle | Start/stop race, safe reconfigure, device loss and teardown |
| Buffer safety | Capacity, alignment, channel layout and no out-of-bounds access |
| Determinism | Seed/state replay and declared cross-backend numerical tolerance |
| DAK integration | AudioSubsys admission, Pytyliki ring/DMA handoff and device-specific verification |

Passing offline CTest establishes only offline DSP behavior. Real-time qualification requires a callback harness, target timing evidence, device lifecycle tests and proof that the callback obeys every restriction.

## 13. Migration path

1. Preserve the current offline renderer and its pack formats.
2. Extract callback-safe C11 kernels from the existing DSP layer only when the code is allocation-free and bounded.
3. Give every kernel a typed input/output contract and scalar reference.
4. Build a preflight graph planner that seals state and allocates all scratch memory before activation.
5. Define the DAK AudioSubsys stream ABI and Pytyliki ring-buffer ownership protocol.
6. Add a standalone callback harness before connecting physical devices.
7. Qualify x86-64 targets independently; never infer Elbrus support from scalar portability.
8. Integrate only after the DAK driver, scheduler and capability lifecycle are verified.

## 14. Explicit non-claims

This profile does not make VentuSample a DAW, VST/AU host, audio driver, kernel subsystem, real-time engine or third general-purpose OS language. It specifies the bounded DSP role that can be integrated with DAK after the native audio service exists.
