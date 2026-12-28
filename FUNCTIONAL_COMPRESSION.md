# Functional Compression Contract — VentuSample

**Target:** VentuSample audio generation and DSP engine  
**Status:** Target architecture added; implementation refactor remains gated on caller/dependency audit and parity tests.

Свести импорт, генерацию, DSP и экспорт к четырём orchestration calls; алгоритмы композиции, render, routing, codecs и realtime callbacks остаются специализированными.

## Four public orchestration mechanisms

| Mechanism | Responsibility | Existing operation families absorbed |
|---|---|---|
| `resolve` | Нормализовать audio assets, sample metadata, generation request, musical profile, presets и audio evidence в единые typed descriptors. | sample/file ingest, format mapping, preset loading, request validation, signal metadata and evidence parsing |
| `plan` | Построить composition/DSP/routing/render graph с порядком операций и бюджетами latency, memory, callback и peak level. | song composition planning, DSP graph selection, stochastic route planning, render/export profile selection |
| `execute` | Выполнить генерацию, sample transforms, DSP blocks, track rendering и analysis через CPU/SIMD/GPU/backend handlers. | composition, track rendering, audio filters, gain/meter, routing, analysis, seeded transforms |
| `commit` | Атомарно опубликовать WAV/MIDI/stems/pack, render manifest, audio evidence и quality telemetry. | wave/midi/stem export, pack assembly, manifest write, loudness/peak receipt, telemetry |

## Implementation owners

- `engines/Ventu.MusicEngine/`
- `integrations/reaper/`
- `native/`
- `examples/`
- `engines/`
- `.architecture/`
- `mobile/`
- `tests/`

## Non-negotiable guards

- Realtime audio callback не выполняет disk/network I/O и не выделяет неограниченную память.
- Seeded/deterministic режимы сохраняют воспроизводимость.
- Preset и format — данные реестра, не отдельные алгоритмы.
- Latency, peak ceiling, sample rate, channel layout и export compatibility остаются проверяемыми контрактами.

## Migration order

1. Inventory exported functions and real call sites; separate wrappers, data/config and leaf algorithms.
2. Move repeated formats, presets, thresholds, units and profiles into typed registries.
3. Route public operations through the four mechanisms while keeping specialized handlers behind them.
4. Add old/new parity tests for normal, boundary, failure, determinism and compatibility cases.
5. Delete a duplicate public implementation only after proving it has no remaining callers and CI passes.

**Important:** This contract does not claim that the source-code migration is already complete. It defines the safe target and the exact migration gate; existing implementation files are intentionally untouched in this first commit.
