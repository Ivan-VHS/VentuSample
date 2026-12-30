# VentuSample: нативная студия семплов и музыки

![VentuSample — Ivan-VHS portfolio hero](docs/uiux/hero.svg)

**IVAN-VHS / IMPERIAL NOIR & GLASS.** Проекты портфеля используют общую визуальную оболочку; назначение, технические границы, зрелость и собственная идентичность каждого продукта остаются определяющими.

**Создай звук. Зафиксируй входные параметры. Отрендери офлайн. Повтори результат.**

VentuSample — рабочая станция для детерминированной генерации сэмплов и офлайн-обработки аудио. Seed, профиль и набор параметров управляют нативным DSP-слоем C11 и аудиоядром C++20; движок создаёт ограниченные PCM16 WAV-файлы и версионированные манифесты паков. Необязательный интерфейс Qt 6 настраивает процесс, но не превращает движок в систему реального времени.

[Сборка и запуск](#сборка-и-проверка) · [Матрица возможностей](docs/FEATURES.md) · [Архитектура](docs/ARCHITECTURE.md) · [Creative Session](docs/VENTUSAMPLE_CREATIVE_SESSION_V1.md) · [Производственный набор CRATE](docs/CRATE_PRODUCTION_SUITE.md) · [Набор пресетов](examples/hip-hop-presets/README.md) · [Указатель документации](docs/README.md)

## Возможности

- **Повторяемая генерация.** Seed, параметры и встроенные процедурные профили позволяют воспроизводить поддерживаемые рендеры.
- **Работа с исходным аудио.** Импорт ограниченных mono/stereo PCM16 WAV, разметка срезов и ресэмплинг по полутонам.
- **Построение грува.** Совмещение лупов, мелодии, ударных и баса с общей временной сеткой, swing и контролируемой вариативностью.
- **Офлайн-обработка.** DSP-графы с явными пределами wet/feedback, контролем RMS и защитой по sample peak.
- **Экспорт активов.** Запись PCM16 WAV, версионированных манифестов, метрик и метаданных исходников.
- **Описание творческой сессии.** Модель Creative Session v1 фиксирует seed, пресет, тайминг, хеши источников, идентификаторы лицензий и последовательность операций. Автоматический сбор состояния и сохранение UI остаются отдельными задачами реализации.
- **Необязательный desktop.** Приложение Qt 6 Widgets подключается по желанию; переносимое ядро собирается без Qt.

## Форматы и границы исполнения

| Поверхность | Контракт | Граница |
|---|---|---|
| Пресеты | `ventusample.preset.v1` | Настройки, проверяемые схемой |
| Обмен паками | `ventusample.pack.v1` / `v2` | JSON-манифест и WAV-активы |
| Результат рендера | RIFF PCM16 stereo WAV | Ограниченная локальная запись с peak/RMS-метаданными |
| Аудиосценарии | Ventu Audio Script v1 (`.vas`) | Декларативный план офлайн DSP-цепочки, не универсальная среда выполнения |
| Плагины | Нативный офлайн DSP-граф | Без realtime-хостинга VST/AU |

VentuSample — не DAW, не realtime-аудиодвижок, не VST/AU-хост, не облачный рендерер и не аппаратный аудиодрайвер. Он не записывает звук в фоне, не управляет устройствами неявно и не отправляет фоновую сетевую телеметрию.

## Сборка и проверка

**Требования:** CMake 3.21+, компилятор C++20 и компилятор C для DSP-слоя C11. Qt 6 Widgets необязателен. На Linux рекомендуется Ninja.

Сборка desktop при наличии Qt 6:

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DVENTU_BUILD_DESKTOP=ON -DVENTU_BUILD_TESTS=ON
cmake --build build --parallel 2
ctest --test-dir build --output-on-failure
```

Qt 6 workstation предоставляет offline generation, управление исходными сэмплами, MIDI export, preset slots, audio-suite dialogs, stochastic routing, plug-in management, output files и generation diagnostics. Отдельный Playback Deck добавляет локальную очередь до 512 файлов, play/pause/stop, предыдущий/следующий трек, seek, громкость, mute, скорость, выбор аудиовыхода, shuffle/repeat, M3U, drag-and-drop и waveform-превью PCM16 WAV. Сгенерированные WAV можно прослушать прямо в VentuSample.

Offline generation и rendering остаются детерминированными и не зависят от плеера. Playback Deck воспроизводит локальные файлы через системный выход Qt Multimedia; кодеки зависят от установленного platform backend, а waveform доступен для WAV, которые принимает ограниченный PCM16 loader. Это не real-time DSP callback, не live recording, не multitrack DAW transport, не VST/AU host, не cloud streaming и не hardware audio driver.

## Требования

- CMake 3.21+.
- Компиляторы C11 и C++20.
- Git.
- Qt 6 Widgets для optional desktop target.
- Qt 6 Multimedia для Playback Deck; без него portable core и остальной desktop остаются доступными, но вкладка локального плеера не собирается.

## Сборка portable core

Qt не требуется:

```sh
cmake -S . -B build-core -DCMAKE_BUILD_TYPE=Release -DVENTU_BUILD_DESKTOP=OFF -DVENTU_BUILD_TESTS=ON
cmake --build build-core --parallel
ctest --test-dir build-core --output-on-failure
```

Цель desktop создаётся только при обнаружении Qt 6 Widgets. Сборка core-only является переносимой базовой конфигурацией. Канонический процесс разработки описан в [CONTRIBUTING.md](CONTRIBUTING.md).

## Интерфейс VentuSample Studio

Изображение — снимок интерфейса VentuSample Studio. Схема рабочего процесса приведена как дополнительный визуальный материал; она не означает наличия realtime-воспроизведения или хостинга внешних плагинов.

![Снимок интерфейса VentuSample Studio](assets/screenshots/ventusample-studio.png)

![Рабочий процесс офлайн-производства VentuSample](assets/readme/workflow.svg)

## Архитектура и свидетельства

Путь обработки данных фиксирован и прозрачен:

```text
Seed + профиль + параметры
          |
          v
Детерминированный генератор
          |
          v
Офлайн DSP-слой C11
          |
          v
Аудиоядро C++20
          |
          +------> PCM16 WAV-файлы
          |
          +------> Версионированный манифест пака
```

Необязательный интерфейс Qt настраивает входы и показывает результаты; он не владеет семантикой рендера. [Архитектура](docs/ARCHITECTURE.md), [матрица возможностей](docs/FEATURES.md), [ADR](docs/adr/README.md) и [математический индекс](math/README.md) определяют ответственность модулей, форматы и численные свидетельства.

## Исследуйте движок

- [CRATE production suite](docs/CRATE_PRODUCTION_SUITE.md) — ограниченный производственный процесс.
- [Hip-hop preset crate](examples/hip-hop-presets/README.md) — детерминированные стартовые пресеты.
- [MIDI и ресэмплинг](docs/MIDI_AND_RESAMPLING.md) — тайминг и обработка высоты тона.
- [Плагины](docs/PLUGINS.md) — границы офлайн DSP-расширений.
- [Quantum Audio Engine](docs/QUANTUM_AUDIO_ENGINE.md) — исследовательский и инженерный статус.

Перед изменением движка, DSP-графа или форматов паков прочитайте [CONTRIBUTING.md](CONTRIBUTING.md). VentuSample распространяется по [Apache-2.0](LICENSE).

**Детерминированные входы. Ограниченная обработка. Явные форматы. Офлайн-рендеринг.**
