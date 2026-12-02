# VentuSample UI/UX

| Surface | Contract |
|---|---|
| Generator | primary task; sound identity → grid → groove → master → source → export |
| Results/Log | separate tabs; readable, selectable and bounded |
| Create action | visible destination, progress, no duplicate render |
| Theme | light/dark tokens only; no musical setting changes |
| Renderer | worker thread; UI stays responsive |
| Source | explicit local PCM16 WAV; no capture |

Platform target: Qt 6 Widgets. Preserve keyboard order, focus, readable disabled state and explicit units. Responsive reflow must be tested before claimed. See [design tokens](ANATIDAE_DESKTOP_DESIGN_SYSTEM.md).

## UI/UX 2026 convergence

See [UI_UX_2026_CONVERGENCE.md](UI_UX_2026_CONVERGENCE.md) for semantic theme tokens, accessibility targets, responsive behavior and motion limits. Generator-specific workflow requirements remain authoritative.

## UI/UX Codex 40026

See [UI/UX Codex 40026](UI_UX_CODEX_40026.md) for the six-cycle engineering contract. Qt adds a tested contrast policy, explicit accessible names for choices and outputs, label-to-control associations, and 40–44 px targets. Worker progress stays truthful; UI feedback remains outside DSP and generator worker code. Keyboard-only, high-DPI and 200% scaling remain release validation tasks.

## Architecture and decomposition contract

### Layer ownership

- **View:** Qt widgets, parameter controls, tabs, logs, result lists and dialogs. A view presents values and emits parameter / command changes; it does not generate audio or own file-format policy.
- **Generator view state / controller:** validates and normalizes user choices, exposes a coherent parameter snapshot, and maps a generation job into visible progress and result state.
- **Generation service:** owns the offline render request, deterministic seed, render lifecycle and structured result. DSP remains in the existing generator layer.
- **Preset and file services:** own serialization, version compatibility, source WAV validation and output destination rules.
- **Telemetry adapter:** exposes bounded render metrics to the optional X-Ray presentation without feeding measurements back into DSP decisions.

The MainWindow composition root wires these responsibilities together. Preset persistence, generation and file inspection must remain testable without constructing a QWidget.

### Current structural pressure

\`src/mainwindow.cpp\` is a 1,436-line translation unit. Keep it as the host composition boundary only; move coherent presentation groups and command orchestration into focused units after their existing ownership and CMake registration are verified. The target structure is not a generic plugin framework.

Proposed responsibility groups:

- window bootstrap, menu composition and application lifecycle;
- generator form / parameter presentation;
- preset and source-file interaction;
- generation controller and progress-state projection;
- results, logs and telemetry presentation;
- theme, accessibility and motion adapter.

### Asynchronous generation contract

- The GUI thread validates input, snapshots parameters and starts one generation job.
- The generation worker owns all expensive DSP and file rendering; it never touches QWidget objects.
- Progress and completion return through queued, lifetime-safe delivery.
- A second render cannot silently replace an active job.
- Closing the window follows an explicit cancellation / completion policy; it must not freeze while an unbounded worker runs.
- Progress labels reflect actual worker progress and never imply that an uncompleted file is ready.

### Domain invariants

UI refactoring must preserve fixed-seed determinism, sample format, sample rate, channel layout, mastering order, output paths, plugin identities and offline rendering semantics. No DSP or RNG behavior changes may be bundled into a presentation refactor.

### Verification

- C++20 / Qt 6 build and CTest.
- Widget tests for accessibility names, keyboard traversal, layout scale and status states.
- Controller tests for validation, duplicate-run prevention, cancellation and stale completion.
- Deterministic audio regression vectors for any change that crosses the generator boundary.
