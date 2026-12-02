# Ventu DAK Audio Graph Language Profile v1

**Language contract:** `ventu.audio-graph/v1`  
**Source extension proposal:** `.vnt`  
**Status:** specified profile; no .vnt parser or language runtime is currently claimed  
**Owner:** VentuSample / Ventu audio domain  
**DAK placement:** bounded user-space audio and media workloads  
**Native integration:** Pytyliki supplies eventual device/backend mechanisms; Reaper owns admission and service orchestration

## 1. Purpose

Ventu is the domain language for describing deterministic audio work: source assets, timing, typed DSP graphs, processing parameters, output formats, resource budgets and render provenance.

Ventu is not a kernel language, driver language or replacement for Reaper. It does not manipulate physical memory, interrupt controllers, DMA registers, audio devices or scheduler state. It describes an audio computation. Reaper decides whether DAK admits that computation; the DAK audio service and Pytyliki backend execute it within native resource and device boundaries.

The current VentuSample product remains an offline C++20 renderer with C11 DSP primitives. The .vnt source surface is a proposed language profile until a parser, graph type checker, deterministic executor, diagnostics, conformance corpus and native integration are implemented.

## 2. Domain laws

1. **Frame time is canonical.** Render scheduling uses integer sample-frame indices. Wall-clock time and floating-point seconds cannot silently determine sample positions.
2. **Explicit formats.** Channel layout, sample format, sample rate and quantization are part of the graph type.
3. **Deterministic input.** Every stochastic operation declares an algorithm ID, seed, version and draw order.
4. **Bounded graph.** Node count, edge count, delay memory, maximum frames, output bytes and processing budget are explicit.
5. **No implicit device access.** A Ventu graph cannot open a sound card, access MMIO or submit DMA directly.
6. **No hidden feedback.** Cycles are rejected unless represented by an explicit bounded delay/state node with defined startup and reset semantics.
7. **No silent clipping.** Saturation, limiting, quantization and peak protection are explicit graph operations with measurable outputs.
8. **Evidence travels with audio.** Render metadata records exact inputs, parameters, graph version, engine version and measured output evidence.

## 3. Source model and modules

A Ventu module contains:

- project identity and language contract version;
- target profile: offline-render or, in a later separately qualified profile, realtime-service;
- source asset declarations and import limits;
- clock and format declarations;
- typed DSP nodes and graph edges;
- parameter values and parameter bounds;
- deterministic seed and PRNG identity;
- resource budgets;
- output assets and manifest version;
- validation and evidence requirements.

Imports are explicit and local by default. No arbitrary dynamic module loading or network source fetching is implied.

## 4. Type system

### 4.1 Audio values

The minimum nominal types are:

- SampleRate;
- FrameIndex and FrameCount;
- ChannelCount and ChannelLayout;
- SampleFormat;
- MonoBuffer<T>, StereoBuffer<T> and MultichannelBuffer<T>;
- AudioBuffer<Format, Rate, Layout, Frames>;
- Parameter<T, Unit, Min, Max>;
- Seed<Algorithm, Version>;
- NodeId, PortId and GraphId.

The following formats are distinct types: PCM16, PCM24, F32 and F64. A type conversion must name the conversion and its quantization or saturation policy.

A mono buffer cannot be connected to a stereo-only input without an explicit channel mapping. A 44.1 kHz node cannot be silently connected to a 48 kHz node; an explicit resampler is required.

### 4.2 Physical units

Time and frequency values carry units. A millisecond parameter is not a frame index. Converting duration to frames requires a sample rate and an explicit rounding mode. Frequency cutoffs must be validated against the Nyquist limit and the selected filter's domain.

Gain, decibels, normalized mix amounts, ratios and sample amplitudes are separate dimensions. An amount in the interval 0–1 is not interchangeable with a value in dBFS.

### 4.3 Graph types

Each node declares typed input and output ports. A connection is accepted only when sample rate, sample format, channel layout, frame convention and parameter domains agree or an explicit adapter node is present.

A graph has one or more source nodes and a declared output set. The graph checker rejects dangling ports, duplicate node identities, invalid edges, illegal cycles, unsupported node versions and ambiguous processing order.

## 5. Graph execution semantics

The canonical representation is a directed typed graph. Evaluation follows a stable topological order. Nodes with no dependency relation may execute in parallel only if their effects, memory ownership and deterministic ordering constraints permit it.

For an ordinary node:

~~~text
input buffers + typed parameters
  -> validate
  -> compute bounded output
  -> validate output evidence
  -> publish node result
~~~

A node failure does not publish a partial buffer as a successful result. The graph uses an explicit failure policy: fail-render, substitute-declared-silence, or skip-optional-branch. The selected policy is part of the graph identity and manifest.

Stateful nodes declare their state size, initialization, reset behavior, checkpoint policy and maximum lifetime. Delay and feedback nodes have bounded ring storage and explicit maximum delay. Unbounded recursive graph evaluation is forbidden.

## 6. Determinism and stochastic processing

A deterministic render is identified by:

- exact source asset digests;
- language and graph schema versions;
- engine and DSP-kernel versions;
- algorithm ID and version for every random source;
- seed, variation and event identity;
- canonical parameter serialization;
- deterministic node and draw order;
- sample rate, channel layout and output format;
- quantization and dither configuration;
- render profile and resource budget.

A single global seed is insufficient when node iteration order, thread scheduling or random draw count can vary. Each stochastic node derives a stable substream from the root seed, node identity, algorithm version and event index. The derivation algorithm is versioned.

Parallel execution must not change the output of a deterministic graph. If a kernel cannot guarantee that property, the graph must declare a nondeterministic profile and the manifest must say so.

Cross-platform bit-identical output is a stronger contract than repeatability on one target. It requires fixed-point or fully specified floating-point behavior, math-library constraints, denormal policy, contraction/FMA rules and quantization. It must not be claimed merely because a seed is present.

## 7. Resource and memory safety

Every render declares:

- maximum input bytes and frame count;
- maximum output bytes and frame count;
- maximum graph nodes and edges;
- maximum parallel branches;
- maximum per-node scratch bytes;
- total working-set limit;
- maximum processing steps or deadline;
- cancellation behavior;
- output publication policy.

The current VentuSample limits—bounded PCM16 mono/stereo WAV import, explicit sample-rate bounds and capped source size/frame count—remain product constraints until a versioned profile deliberately changes them.

Buffers use caller-owned or graph-owned storage with explicit lifetimes. A node cannot retain a buffer past graph teardown unless ownership is transferred through a registered output handle. In-place processing requires a declared aliasing contract.

The graph validates every length calculation before allocation or indexing. A resource-exhaustion error cancels the render and discards uncommitted outputs.

## 8. Core node families

### 8.1 Sources and asset operations

- local PCM source;
- bounded slice/chop;
- channel map;
- explicit resampler;
- sample-rate converter;
- frame-domain trim and pad.

Imported files are treated as untrusted binary input. The RIFF/WAVE parser validates chunk sizes, format, channels, block alignment, sample rate, declared frames and total file bounds before reading sample data.

### 8.2 Generators

- seeded oscillator and procedural source;
- deterministic drum/one-shot source;
- event-sequence and pattern source;
- bounded noise generator;
- envelope and modulation source.

Every generator declares phase reset, seed stream, interpolation and numerical policy.

### 8.3 DSP processors

- filters with explicit topology and cutoff bounds;
- gain and pan;
- saturation and clipping;
- compressor and limiter;
- delay and reverb with bounded state;
- ring modulation;
- bit-depth reduction;
- stereo width and channel matrix;
- analysis nodes for peak, RMS, crest and spectral evidence.

The catalogue of named modules is a set of identities, not proof that every identity has a distinct implementation. Each public node maps to a versioned kernel implementation and has an independent validation record.

### 8.4 Output and evidence

The output path declares codec/container, bit depth, channel order, sample rate, overwrite behavior and metadata policy. PCM16 output includes an explicit conversion and clipping policy. A render produces a manifest with source digests, parameter values, seed provenance, engine versions, output digest and measured evidence.

## 9. DAK execution profile

The first DAK profile is offline-render. It is suitable for sample generation, system sounds, accessibility audio assets, notification packs and bounded media processing.

A DAK service request carries:

- graph schema and version;
- validated graph digest or serialized graph;
- source asset handles;
- output handle or publication scope;
- request identity and cancellation token;
- resource budget;
- capability references;
- deterministic/reproducibility requirements.

Reaper owns the policy decision and service lifecycle. DAK native services validate the request again, enforce memory and process isolation, and mediate file publication. Pytyliki provides native audio-device or memory primitives only through an authorized service backend.

Ventu does not call device drivers, own interrupt handlers, change scheduling policy, or access kernel memory.

### 9.1 Future real-time profile

A realtime profile is not implied by the current offline engine. It may be introduced only after DAK has:

- a preemptive scheduler with qualified priority and deadline behavior;
- a pinned, non-pageable audio working set;
- preallocated ring buffers and lock-free or bounded handoff;
- a native device backend and DMA ownership protocol;
- a measured worst-case execution budget;
- underrun, overrun, device-removal and recovery behavior;
- QEMU or hardware evidence for the actual target.

Realtime nodes must be allocation-free and bounded. No filesystem access, blocking IPC, dynamic plugin loading or unbounded logging is permitted on the audio callback path.

## 10. Illustrative Ventu source

The following is proposed .vnt syntax, not executable VentuSample input:

~~~text
project dak.notification_pack
language ventu.audio-graph/v1

target offline_render
clock sample_rate 48000 Hz
format pcm16 stereo

budget {
  input_bytes <= 16 MiB
  output_bytes <= 32 MiB
  max_frames <= 960000
  working_set <= 64 MiB
  max_nodes <= 64
  max_parallel_branches <= 4
}

seed algorithm splitmix64 version 1 value 0x000000000000002A

graph notification {
  source tone = oscillator(frequency: 880 Hz, frames: 9600)
  node env = envelope(attack: 8 ms, release: 120 ms)
  node shape = multiply(tone, env)
  node gain = gain(shape, db: -12 dB)

  output pcm = quantize(gain, format: pcm16)
  export pcm as local_asset("notification.wav")
}
~~~

The example expresses a desired graph. It must not be treated as a parser or runtime test until the source language is implemented.

## 11. Reaper and Pytyliki integration

The boundary is:

~~~text
Ventu source
 -> Ventu parser and graph checker
 -> ventu.audio-graph/v1
 -> Reaper service admission and capability policy
 -> DAK audio service
 -> Pytyliki native memory/device backend
 -> output asset + versioned evidence
~~~

Reaper must not reinterpret Ventu DSP node semantics. Ventu must not add new system effects. Pytyliki must not parse .vnt. The DAK audio service is the trusted translation and resource-enforcement boundary.

The Ventu graph schema is distinct from Reaper's typed IR, DABI64 Desktop Host messages and pytyliki.c-abi.v1. Conversion between them is explicit and versioned.

## 12. Conformance corpus

Required positive fixtures:

- mono and stereo graph type compatibility;
- explicit sample-rate conversion;
- deterministic rerender with equal input provenance;
- stable stochastic substreams under independent-node scheduling;
- valid bounded feedback with delay state;
- valid PCM16 quantization and manifest round-trip;
- cancellation before output publication.

Required negative fixtures:

- channel/layout mismatch;
- sample-rate mismatch without resampler;
- Nyquist violation;
- frame/byte overflow;
- oversized RIFF chunk and truncated WAV;
- dangling edge, duplicate identity and illegal cycle;
- stale asset handle;
- missing seed algorithm version;
- working-set and deadline exhaustion;
- implicit device access and unbounded callback operation;
- partial output publication after failure.

## 13. Current implementation boundary

The existing VentuSample C++20/C11 engine supports bounded offline generation and DSP. It does not currently provide a .vnt parser, language compiler, general graph source language, live DAW host, audio-device backend or DAK kernel service. These remain separate implementation milestones.

A feature is implemented only when its parser/validator, typed graph semantics, executor, diagnostics, tests and actual DAK/native integration all exist. A module name, preset catalogue or schema alone is not executable support.


**Related execution profile:** [Ventu DAK DSP Execution Profile v1](DAK_DSP_EXECUTION_PROFILE_V1.md). This document specifies the source/graph language; the execution profile specifies native stream and callback integration. Neither implies a shipped .vnt parser or realtime engine.
