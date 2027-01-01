# VentuSample — Sovereign Roadmap 2027.1

**Локальный срез единого портфельного плана; не самостоятельная дорожная карта.**  
Канонический источник: [Reaper / SOVEREIGN-ROADMAP.md](https://github.com/Ivan-VHS/Reaper/blob/main/SOVEREIGN-ROADMAP.md)  
Машинный реестр: [sovereign-roadmap.v1.json](https://github.com/Ivan-VHS/Reaper/blob/main/sovereign-roadmap.v1.json)  
Локальная привязка: [sovereign-roadmap.binding.v1.json](sovereign-roadmap.binding.v1.json)  
Репозиторий: Ivan-VHS/VentuSample · SHA источника `c34b5f187a8f27f731089bf490698934e52e8b80`

## Роль и границы

**Sole audio-production, DSP, beat and sample-pack owner**  
Local-first deterministic hip-hop beat generation, audio DSP, cohesive sample packs, mastering and export.

- Keep audio production, DSP and DAW modules exclusively in VentuSample.
- Use explicit seeds and versioned manifests for reproducible generation.
- Bound PCM/WAV parsing and rendering; never silently overwrite source audio.
- Keep creative workflows local-first and distinguish real-time audio from offline rendering.

## Единый порядок фаз

S0 — инвентаризация → S1 — Reaper semantics/toolchain → S2 — безопасная автоматизация и SVG quality gate → S3 — OS/hardware evidence → S4 — research/workbenches → S5 — game engine/game → S6 — releases/independent verification.

## Задачи владельца

### VS-001 — Stabilize deterministic beat/sample generation profiles and pack manifests
**Фаза:** S4 · **Статус:** planned · **Риск:** medium  
**Зависимости:** нет  
**Приёмка:** fixed-seed golden project and asset manifest fixtures

### VS-002 — Verify bounded PCM/WAV processing and DSP correctness
**Фаза:** S4 · **Статус:** planned · **Риск:** medium  
**Зависимости:** VS-001  
**Приёмка:** numerical parity, clipping, malformed file, overflow and duration-limit tests

### VS-003 — Complete cohesive pack generation, mastering/export and reproducible metadata
**Фаза:** S4 · **Статус:** planned · **Риск:** medium  
**Зависимости:** VS-001, VS-002  
**Приёмка:** same inputs and seeds reproduce declared outputs and provenance

### VS-004 — Release offline production workstation and desktop workflow
**Фаза:** S6 · **Статус:** planned · **Риск:** medium  
**Зависимости:** VS-003, BUPT-003  
**Приёмка:** clean CMake builds, export smoke tests, persistence and platform limits

### VS-005 — Close CRATE sample intelligence, chop-map corpus calibration and MPC workflow
**Фаза:** S4 · **Статус:** planned · **Риск:** medium  
**Зависимости:** VS-001, VS-002  
**Приёмка:** rights-cleared golden corpus; deterministic chop maps for fixed source digest/settings; transient false-positive/miss calibration; source remains immutable; saved chop maps link to Creative Session and pack manifest; legacy four-slice generator/preset compatibility is preserved

### VS-006 — Expand procedural synthesis and reusable instrument preset contracts
**Фаза:** S4 · **Статус:** planned · **Риск:** medium  
**Зависимости:** VS-001  
**Приёмка:** seeded waveform/envelope golden vectors and named tolerances; invalid ranges, zero-length stages, frame bounds and non-finite values fail closed; allocation and offline throughput are measured; existing renderer compatibility tests pass

### VS-007 — Unify Cohesive Pack Foundry and CINEFORGE pack-level evidence
**Фаза:** S4 · **Статус:** planned · **Риск:** medium  
**Зависимости:** VS-001, VS-002, VS-003, VS-006  
**Приёмка:** fixed-seed output is reproducible; manifest resolves every artifact with format/metadata; duplicate/missing/unreferenced files fail validation; existing destinations are not overwritten; stems, synthesis layers and source separation remain distinct

### VS-008 — Calibrate generation intelligence and sound-quality recommendations
**Фаза:** S4 · **Статус:** planned · **Риск:** medium  
**Зависимости:** VS-002, VS-003  
**Приёмка:** silent, clipped, phase-inverted, short, malformed and non-finite fixtures; calibrated profile thresholds; bounded explainable recommendations remain non-mutating until approved; technical PASS is not represented as artistic quality

### VS-009 — Connect Creative Session capture, autosave, recovery and pack provenance
**Фаза:** S4 · **Статус:** planned · **Риск:** medium  
**Зависимости:** VS-001, VS-003  
**Приёмка:** canonical deterministic session JSON; stable bounded event sequence; session points to the render that completed; crash recovery and incompatible-schema tests pass; source paths are never silently rewritten

### VS-010 — Complete offline Session Studio arrangement and portable project assets
**Фаза:** S4 · **Статус:** planned · **Риск:** medium  
**Зависимости:** VS-009  
**Приёмка:** project graph round-trips stable IDs; tempo/meter, waveform, clip trim/fade, grid/loop/punch and MIDI are covered; identical offline input renders deterministically; asset relocation reports missing files without silent substitution; live/hard-real-time claims are kept separate

### VS-011 — Harden VAS processing language and VST3/Reaper federation boundaries
**Фаза:** S4 · **Статус:** planned · **Риск:** medium  
**Зависимости:** VS-008, VS-009  
**Приёмка:** VAS diagnostics and bounded inputs are stable; executable catalogue entries map to tested native implementations; Reaper orchestration cannot bypass local validation or mutate audio outside VentuSample; partial/unsupported VST3 SDK and callback capabilities fail visibly

### VS-012 — Close native desktop UX, accessibility, cross-platform release and portfolio conformance
**Фаза:** S6 · **Статус:** planned · **Риск:** medium  
**Зависимости:** VS-007, VS-010, VS-011  
**Приёмка:** clean Windows/Linux release builds and CTest on named environments; Qt/optional branches and package manifests validate; UI smoke, keyboard/focus/reduced-motion evidence exists; artifact provenance is reproducible; architecture inventory matches source/tests; audio-production ownership stays exclusive to VentuSample

## Глобальное правило SVG

Каждый SVG во всех репозиториях должен быть не менее 209920 байт (205 × 1024). Файл остаётся валидным, визуальный результат и доступность сохраняются; увеличивать размер бессмысленным padding запрещено. Проверку и критерии ведёт RPR-014 в каноническом реестре.

## Завершение

verified требует реализации на точном commit, свежих обязательных checks и artifact/test evidence с SHA-256. Отсутствующие, пропущенные или устаревшие проверки не считаются PASS. Приоритеты, зависимости и статус меняются только в каноническом реестре Reaper.
