# Reaper language integration

VentuSample remains the native C++20 audio generator, DSP pipeline and workstation. Reaper 0.2 is used as an optional offline orchestration and metadata-audit layer; it does not enter the real-time audio callback, render audio, decode WAV files or replace the C++ DSP engine.

## Executable example

\`automation/reaper/pack_audit.rpr\` consumes a generated \`ventusample.pack.v2\` JSON manifest. It validates tonal and stochastic metadata, derives normalized metrics, performs a read-only self-comparison, and emits a versioned Reaper comparison report.

The integration CI first runs the existing native generator test, which creates a real fixture under the system temporary directory. \`automation/reaper/prepare_fixture.py\` checks the exact v2 schema and copies the manifest into the bounded CI workspace. Reaper then parses and executes the script with both its tree-walk and bytecode VM engines.

## Run from the repository root

\`\`\`sh
cmake -S . -B build -DVENTU_BUILD_DESKTOP=OFF -DVENTU_BUILD_TESTS=ON
cmake --build build --parallel --target ventusample_tests
ctest --test-dir build --output-on-failure -R '^ventusample-generator$'
python automation/reaper/prepare_fixture.py
PYTHONPATH=/path/to/Reaper python -m reaper --check automation/reaper/pack_audit.rpr
PYTHONPATH=/path/to/Reaper python -m reaper --engine vm automation/reaper/pack_audit.rpr
\`\`\`

## Boundaries

- VentuSample owns audio generation, waveform processing, sample placement, stochastic routing, plugin lifecycle and export.
- Reaper owns only offline orchestration, JSON contract validation and report generation.
- WAV files are not opened by Reaper's manifest adapter.
- No native library is loaded by this script; the separate legacy C ABI expression bridge is not needed for this workflow.
- The Reaper Python runtime is the language reference. Full C17 Reaper compiler parity is not claimed.


## Reaper-owned offline pipeline v1

The Reaper repository now owns the versioned admission and lifecycle contract at `federation/ventusample/offline_pipeline_v1.rpr` (binding `RPR-FED-005`, adapter `ventusample.audio`). VentuSample consumes that source through `automation/reaper/offline_pipeline_adapter_v1.rpr`; it does not copy or fork the policy into a second implementation.

The new contract covers the 23-field offline render request, local destination/path checks, format and sample-rate bounds, deterministic built-in effect metadata, acyclic route admission, estimated render memory, worker/queue/deadline budgets, backpressure, cancellation, bounded retries, idempotent operation replay and optimistic generation checks. It is policy and validation code only: native synthesis, DSP, actual memory measurement, media I/O, worker scheduling, persistent job storage and device callbacks remain VentuSample responsibilities.

The Reaper contract is pinned by commit `d5f2d445a76c541fb1fc2d06cefa2676a348a924` so CI consumes an immutable source revision. The Reaper repository has its own workflow that runs the 52-check conformance suite in the tree-walk runtime and bytecode VM. VentuSample's `reaper-language.yml` also runs the cross-repository adapter in both engines after the native generator fixture is built.

Run the adapter locally from the VentuSample repository root:

```sh
PYTHONPATH=/path/to/Reaper python -m reaper --check automation/reaper/offline_pipeline_adapter_v1.rpr
PYTHONPATH=/path/to/Reaper python -m reaper automation/reaper/offline_pipeline_adapter_v1.rpr
PYTHONPATH=/path/to/Reaper python -m reaper --engine vm automation/reaper/offline_pipeline_adapter_v1.rpr
```

See [Reaper-owned VentuSample offline pipeline v1](https://github.com/Ivan-VHS/Reaper/blob/d5f2d445a76c541fb1fc2d06cefa2676a348a924/docs/VENTUSAMPLE_REAPER_FEDERATION_V1.md) for the request layout, invariants, diagnostics and limitations.
