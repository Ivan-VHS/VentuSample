# VentuSample — Sovereign Roadmap 2027.1

**Срез единого портфельного плана.** Самостоятельной дорожной картой этот файл не является.  
**Канонический источник:** [Ivan-VHS/Reaper / SOVEREIGN-ROADMAP.md](https://github.com/Ivan-VHS/Reaper/blob/main/SOVEREIGN-ROADMAP.md)  
**Машинный реестр:** [sovereign-roadmap.v1.json](https://github.com/Ivan-VHS/Reaper/blob/main/sovereign-roadmap.v1.json)  
**Локальная привязка:** sovereign-roadmap.binding.v1.json  
**Версия:** 2027.1 · **Репозиторий:** Ivan-VHS/VentuSample

## Назначение и границы

**Роль:** Sole audio-production, DSP, beat and sample-pack owner.  
**Фокус:** Local-first deterministic hip-hop beat generation, audio DSP, cohesive sample packs, mastering and export.

- Keep audio production, DSP and DAW modules exclusively in VentuSample.
- Use explicit seeds and versioned manifests for reproducible generation.
- Bound PCM/WAV parsing and rendering; never silently overwrite source audio.
- Keep creative workflows local-first and distinguish real-time audio from offline rendering.

## Порядок портфеля

- **S0:** единая инвентаризация, владение, binding и консолидация документов.
- **S1:** семантика и toolchain Reaper.
- **S2:** типизированные межрепозиторные контракты и безопасная автоматизация.
- **S3:** нативная система, hardware и evidence.
- **S4:** исследовательские и производственные workbenches.
- **S5:** игровой движок и игра-клиент.
- **S6:** релизы, совместимость и независимая проверка.

Локальный список ниже показывает только задачи-владельцы этого репозитория. Зависимости и статусы синхронизируются с каноническим JSON. Нельзя переупорядочивать задачи локально или считать зависимость выполненной без receipt.

## Задачи репозитория

### VS-001 — Stabilize deterministic beat/sample generation profiles and pack manifests
**Фаза:** S4 · **Статус:** planned  
**Зависимости:** нет  
**Приёмка:** fixed-seed golden project and asset manifest fixtures

### VS-002 — Verify bounded PCM/WAV processing and DSP correctness
**Фаза:** S4 · **Статус:** planned  
**Зависимости:** VS-001  
**Приёмка:** numerical parity, clipping, malformed file, overflow and duration-limit tests

### VS-003 — Complete cohesive pack generation, mastering/export and reproducible metadata
**Фаза:** S4 · **Статус:** planned  
**Зависимости:** VS-001, VS-002  
**Приёмка:** same inputs and seeds reproduce declared outputs and provenance

### VS-004 — Release offline production workstation and desktop workflow
**Фаза:** S6 · **Статус:** planned  
**Зависимости:** VS-003, BUPT-003  
**Приёмка:** clean CMake builds, export smoke tests, persistence and platform limits

## Критерий завершения

Статус **verified** допустим только при наличии результата реализации на точном commit, свежих успешных обязательных checks и artifact/test evidence с SHA-256. Отсутствующие или устаревшие данные не являются PASS.

## Исполнение

Reaper формирует порядок и проверяет условия. Реализация производится в этом репозитории его нативными инструментами и языками. До прохождения S2 удалённое автономное изменение репозитория запрещено; локальные изменения — только на чистой topic branch с явным подтверждением, ограниченными путями и восстановлением.
