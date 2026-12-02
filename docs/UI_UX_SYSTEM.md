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

## 40026 Codex

The normative six-cycle / 666-rule contract is maintained in [UI/UX Codex 40026](UI_UX_CODEX_40026.md). Qt now provides a tested contrast policy, accessible names for buttons/fields/choices, label-to-slider associations, and larger interactive targets. Worker and DSP execution remain separate from all accessibility and presentation code. Manual keyboard-only, high-DPI and 200% scaling checks remain part of release validation.

## UI/UX Codex 40026

See [UI/UX Codex 40026](UI_UX_CODEX_40026.md) for the six-cycle / 666-rule engineering contract. Qt adds a tested contrast policy, explicit accessible names for choices and outputs, label-to-control associations, and 40–44 px targets. Worker progress stays truthful; UI feedback remains outside DSP and generator worker code. Keyboard-only, high-DPI and 200% scaling remain release validation tasks.

## Anatidae desktop visual refinement

The Qt studio uses the shared 5 px white-blue-red identity band above its existing brand header. Preserve the generator-first workflow, clear control grouping, explicit units, visible focus and 40–44 px interaction targets. Theme and motion effects remain presentation-only and must not change sample generation, seed repeatability, PCM output or worker-thread behavior.
