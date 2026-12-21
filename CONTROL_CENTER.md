# VentuSample — System Control Center

**Главное приложение-навигатор:** control-center/index.html

Единая навигация по desktop-приложению, генератору, sampler/DSP-движку, plugin manager, маршрутизации и производственным интеграциям.

## Запуск
Из корня репозитория: python -m http.server 8080 --directory control-center
Откройте http://localhost:8080.

## Проверка
python control-center/validate.py

## Главное приложение
**VentuSample Studio** — src/main.cpp
Главная Qt desktop-точка входа и производственная оболочка.

## Слои проекта
### Системные приложения
- **Main Window** — `src/mainwindow.cpp`: Основное окно рабочей станции. [primary]
- **CineForge** — `src/cineforge_window.cpp`: Генерация и формирование sample packs. [partial]
- **Audio Suite** — `src/audio_suite.cpp`: Набор аудио-инструментов. [partial]

### Вспомогательные приложения
- **REAPER Track Health** — `integrations/cockos-reaper/Kora_Track_Health.lua`: Помощник диагностики дорожек. [tool]
- **REAPER Marker Report** — `integrations/cockos-reaper/Kora_Marker_Region_Report.lua`: Отчёт маркеров и регионов. [tool]
- **Project Quality** — `src/project_quality.cpp`: Проверки состояния проекта и сессии. [tool]

### Системы и подсистемы
- **Deterministic Generator** — `src/generator.cpp`: Генерация на основе seed и ограниченных параметров. [primary]
- **Native DSP Engine** — `src/native_dsp/block_engine.c`: Нативная обработка аудиоблоков. [primary]
- **Plugin Manager** — `src/plugin_manager.cpp`: Управление производственными плагинами. [partial]
- **Stochastic Routing** — `src/stochastic_routing.cpp`: Воспроизводимая маршрутизация эффектов. [partial]

### Фреймворки и контракты
- **CMake Build** — `CMakeLists.txt`: Корневая сборочная конфигурация. [primary]
- **Module Layer** — `modules`: Модульная структура проекта. [partial]
- **REAPER Audio Contract** — `integrations/reaper/audio_contract.rpr`: Контракт интеграции с Reaper. [docs]

### Графика и дизайн
- **IVHS Color System** — `design-system/ivhs-color-system-v1.css`: Общие цветовые токены. [primary]
- **Ivan-VHS Brand** — `assets/ivan-vhs-brand.svg`: Общий брендовый знак. [docs]
- **UI / UX Layer** — `src/ui_ux.cpp`: Реализация интерфейсного слоя. [partial]

### Остальные программные слои
- **Integrations** — `integrations`: REAPER и ecosystem adapters. [partial]
- **Native DSP** — `src/native_dsp`: Аудио processing слой. [partial]
- **Documentation** — `docs`: Архитектура и production boundaries. [docs]
- **CI Workflows** — `.github/workflows`: Repeatability, quality и сборка. [tool]

## Definition of done
Наличие пути в каталоге не означает полной реализации. Готовность подтверждается только согласованными кодом, тестами, документацией, совместимостью и CI evidence. Host-приложения, прототипы и документационные контракты маркируются отдельно.

Визуальная оболочка использует общий Ivan-VHS язык: чёрная основа, белая типографика, жёлтые сигналы, системные шрифты, адаптивная сетка и reduced-motion support.
