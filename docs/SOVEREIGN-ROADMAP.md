# VentuSample — Sovereign Roadmap 2027.1

**Локальный срез единого портфельного плана.** Не является самостоятельной дорожной картой.  
**Канонический источник:** [Ivan-VHS/Reaper/SOVEREIGN-ROADMAP.md](https://github.com/Ivan-VHS/Reaper/blob/main/SOVEREIGN-ROADMAP.md)  
**Машинный реестр:** [sovereign-roadmap.v1.json](https://github.com/Ivan-VHS/Reaper/blob/main/sovereign-roadmap.v1.json)  
**Локальная привязка:** [sovereign-roadmap.binding.v1.json](sovereign-roadmap.binding.v1.json)  
**Версия:** 2027.1 · **Репозиторий:** Ivan-VHS/VentuSample  
**Сгенерировано из SHA:** `cb5c60fa3ab946dc2e64e5469577fb77295b810a`

## Роль и границы

**Роль:** Sole audio-production, DSP, beat and sample-pack owner.  
**Фокус:** Local-first deterministic hip-hop beat generation, audio DSP, cohesive sample packs, mastering and export.

- Keep audio production, DSP and DAW modules exclusively in VentuSample.
- Use explicit seeds and versioned manifests for reproducible generation.
- Bound PCM/WAV parsing and rendering; never silently overwrite source audio.
- Keep creative workflows local-first and distinguish real-time audio from offline rendering.

## Единый порядок фаз

S0 — инвентаризация и консолидация → S1 — семантика и toolchain Reaper → S2 — межрепозиторные контракты и безопасная автоматизация → S3 — нативная система и hardware evidence → S4 — исследования и workbenches → S5 — движок и игра-клиент → S6 — релизы и независимая проверка.

Портфельный приоритет, зависимости и статус определяются только каноническим реестром Reaper. Локальный список ниже — фильтр задач с владельцем `ventusample`.

## Задачи этого репозитория

### VS-001 — Stabilize deterministic beat/sample generation profiles and pack manifests
**Фаза:** S4 · **Статус:** planned · **Риск:** medium  
**Зависимости:** нет  
**Критерий приёмки:** fixed-seed golden project and asset manifest fixtures

### VS-002 — Verify bounded PCM/WAV processing and DSP correctness
**Фаза:** S4 · **Статус:** planned · **Риск:** medium  
**Зависимости:** VS-001  
**Критерий приёмки:** numerical parity, clipping, malformed file, overflow and duration-limit tests

### VS-003 — Complete cohesive pack generation, mastering/export and reproducible metadata
**Фаза:** S4 · **Статус:** planned · **Риск:** medium  
**Зависимости:** VS-001, VS-002  
**Критерий приёмки:** same inputs and seeds reproduce declared outputs and provenance

### VS-004 — Release offline production workstation and desktop workflow
**Фаза:** S6 · **Статус:** planned · **Риск:** medium  
**Зависимости:** VS-003, BUPT-003  
**Критерий приёмки:** clean CMake builds, export smoke tests, persistence and platform limits

### VS-005 — Close CRATE sample intelligence, chop-map corpus calibration and MPC workflow
**Фаза:** S4 · **Статус:** planned · **Риск:** medium  
**Зависимости:** VS-001, VS-002  
**Критерий приёмки:** rights-cleared golden corpus; deterministic chop maps for fixed source digest/settings; transient false-positive/miss calibration; source remains immutable; saved chop maps link to Creative Session and pack manifest; legacy four-slice generator/preset compatibility is preserved

### VS-006 — Expand procedural synthesis and reusable instrument preset contracts
**Фаза:** S4 · **Статус:** planned · **Риск:** medium  
**Зависимости:** VS-001  
**Критерий приёмки:** seeded waveform/envelope golden vectors and named tolerances; invalid ranges, zero-length stages, frame bounds and non-finite values fail closed; allocation and offline throughput are measured; existing renderer compatibility tests pass

### VS-007 — Unify Cohesive Pack Foundry and CINEFORGE pack-level evidence
**Фаза:** S4 · **Статус:** planned · **Риск:** medium  
**Зависимости:** VS-001, VS-002, VS-003, VS-006  
**Критерий приёмки:** fixed-seed output is reproducible; manifest resolves every artifact with format/metadata; duplicate/missing/unreferenced files fail validation; existing destinations are not overwritten; stems, synthesis layers and source separation remain distinct

### VS-008 — Calibrate generation intelligence and sound-quality recommendations
**Фаза:** S4 · **Статус:** planned · **Риск:** medium  
**Зависимости:** VS-002, VS-003  
**Критерий приёмки:** silent, clipped, phase-inverted, short, malformed and non-finite fixtures; calibrated profile thresholds; bounded explainable recommendations remain non-mutating until approved; technical PASS is not represented as artistic quality

### VS-009 — Connect Creative Session capture, autosave, recovery and pack provenance
**Фаза:** S4 · **Статус:** planned · **Риск:** medium  
**Зависимости:** VS-001, VS-003  
**Критерий приёмки:** canonical deterministic session JSON; stable bounded event sequence; session points to the render that completed; crash recovery and incompatible-schema tests pass; source paths are never silently rewritten

### VS-010 — Complete offline Session Studio arrangement and portable project assets
**Фаза:** S4 · **Статус:** planned · **Риск:** medium  
**Зависимости:** VS-009  
**Критерий приёмки:** project graph round-trips stable IDs; tempo/meter, waveform, clip trim/fade, grid/loop/punch and MIDI are covered; identical offline input renders deterministically; asset relocation reports missing files without silent substitution; live/hard-real-time claims are kept separate

### VS-011 — Harden VAS processing language and VST3/Reaper federation boundaries
**Фаза:** S4 · **Статус:** planned · **Риск:** medium  
**Зависимости:** VS-008, VS-009  
**Критерий приёмки:** VAS diagnostics and bounded inputs are stable; executable catalogue entries map to tested native implementations; Reaper orchestration cannot bypass local validation or mutate audio outside VentuSample; partial/unsupported VST3 SDK and callback capabilities fail visibly

### VS-012 — Close native desktop UX, accessibility, cross-platform release and portfolio conformance
**Фаза:** S6 · **Статус:** planned · **Риск:** medium  
**Зависимости:** VS-007, VS-010, VS-011  
**Критерий приёмки:** clean Windows/Linux release builds and CTest on named environments; Qt/optional branches and package manifests validate; UI smoke, keyboard/focus/reduced-motion evidence exists; artifact provenance is reproducible; architecture inventory matches source/tests; audio-production ownership stays exclusive to VentuSample

## Условия завершения

Задача получает статус **verified** только при наличии реализации на точном commit, свежих успешных обязательных checks и artifact/test evidence с SHA-256. Неизвестные, пропущенные или устаревшие проверки не считаются PASS. Технические спецификации и evidence-файлы остаются подчинёнными источниками; их наличие само по себе не означает выполнения задачи.

Изменение портфельного объёма, фаз, зависимостей и приоритетов производится в Reaper. До прохождения S2 удалённый автономный apply закрыт; локальные правки — только на чистой topic branch, с разрешёнными путями, явным одобрением и обратимым изменением.
