# VentuSample — офлайн-мастерская аудио и сэмплов

<!-- README_LANGUAGE_SWITCHER -->
**Языки:** [English](README.md) · [简体中文](README.zh-CN.md) · [Русский](README.ru.md) · [Українська](README.uk.md)
<!-- /README_LANGUAGE_SWITCHER -->
> Карта проектов: [единый каталог проектов Ivan-VHS](https://github.com/Ivan-VHS/Reaper/blob/main/docs/IVAN_VHS_PORTFOLIO_INDEX.md).

![VentuSample — Ivan-VHS portfolio hero](docs/uiux/hero.svg)

**IVAN-VHS / IMPERIAL NOIR & GLASS.** Проект входит в инженерный портфель с общей визуальной оболочкой; аудиопродукционная идентичность VentuSample и семантика звуковых данных остаются определяющими. [Стандарт портфельного бренда](https://github.com/Ivan-VHS/Reaper/blob/main/docs/IVAN_VHS_PORTFOLIO_BRAND_STANDARD_V1.md).

**Детерминированная offline-генерация аудио, обработка сэмплов и production-workstation.**


VentuSample — рабочая среда для процедурной генерации и офлайн-обработки аудио. Ядро C++20 и DSP-слой C11 создают и обрабатывают звук на основе явных параметров, пресетов и seed. Необязательный desktop-интерфейс Qt 6 помогает настроить сессию, а рендеринг выполняется офлайн и создаёт файлы, которые можно проверять, повторно использовать и передавать.

[Быстрый старт](#сборка-мастерской) · [Матрица возможностей](docs/FEATURES.md) · [Производственный процесс CRATE](docs/CRATE_PRODUCTION_SUITE.md) · [Hip-hop пресеты](examples/hip-hop-presets/README.md) · [Архитектура](docs/ARCHITECTURE.md) · [Документация](docs/README.md) · [English](README.md) · [Українська](README.uk.md) · [简体中文](README.zh-CN.md)

## Создание и обработка звука

- **Генерация по seed.** Повторяйте поддерживаемые рендеры с теми же seed, параметрами и одним из 14 документированных процедурных стилей.
- **Построение грува.** Создавайте лупы, мелодии, ударные, басовые партии и наборы one-shot с согласованным таймингом и управляемыми вариациями.
- **Настройка pocket.** Процесс CRATE поддерживает 60–190 BPM, swing 50–68% и ограниченное смещение snare.
- **Работа с исходным сэмплом.** Импортируйте mono/stereo PCM16 WAV в пределах контракта, размещайте четыре среза и меняйте высоту тона шагами до ±12 полутонов.
- **Офлайн-обработка.** Создавайте детерминированные DSP-маршруты с ограниченными wet/feedback, контролем RMS, фильтрацией, сатурацией, стереокомпрессией и защитой пикового уровня.
- **Анализ результата.** Просматривайте peak, RMS, crest factor и поддерживаемые измерения integrated LUFS. Integrated LUFS рассчитывается только для файлов длительностью от 400 мс.
- **Экспорт паков.** Создавайте PCM16 WAV-файлы с версионируемыми манифестами ventusample.pack и сопутствующими метаданными.
- **Процесс CRATE.** Последовательно работайте с исходным материалом, нарезкой, pocket, ударными, лупами, аранжировкой, текстурами, маршрутизацией, миксом и экспортом.

Ограничения импорта WAV: mono или stereo PCM16, 8–192 кГц, до 128 MiB и 20 миллионов кадров. Актуальный объём поддержки приведён в [матрице возможностей](docs/FEATURES.md).

## Сборка мастерской

**Требования:** CMake 3.21+, компилятор C++20 и компилятор C для DSP-слоя C11. Qt 6 Widgets необязателен. Для Linux рекомендуется Ninja.

Временная шкала теперь используется офлайн-моделью проекта как общий контракт музыкальных координат. Первый интегрированный workflow выравнивает дорожки генератора по BPM, числу тактов и sample rate, сохраняет позиции клипов и MIDI-события и печатает отдельные стемы. Автоматическая транскрипция и детекция темпа не заявляются.

~~~sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DVENTU_BUILD_DESKTOP=ON -DVENTU_BUILD_TESTS=ON
cmake --build build --parallel 2
ctest --test-dir build --output-on-failure
```

| Область | Текущий контракт |
|---|---|
| Входной WAV | PCM16, mono/stereo, 8–192 kHz, до 128 MiB и 20 млн кадров |
| Chopping | Четыре среза; semitone resampling от -12 до +12 |
| Variation | Явные или производные seed; phrase turns каждые четыре такта |
| Timing | Общий swing, snare offset и ограниченная micro-humanization |
| Processing | Offline-фильтры, saturation и linked-stereo bus compression |
| Export | PCM16 WAV и pack manifest v2 |
| Analysis | Peak, RMS, crest и gated integrated LUFS |
| Presets | Версионированный JSON-контракт ventusample.preset.v1 |

Integrated LUFS рассчитывается для файлов длительностью не менее 400 мс. Mastering pass не задаёт обязательную громкость и не заявляет соответствие EBU R128. Процедурные профили — оригинальные наборы параметров, а не эмуляция конкретных артистов или записей.

## Стартовые presets

| Файл | Параметры |
|---|---|
| east-coast-pocket-93.json | 93 BPM, 58% swing |
| boom-bap-crate-88.json | 88 BPM, 62% swing |
| g-unit-knock-93.json | 93 BPM, 56% swing |
| golden-era-chop-90.json | 90 BPM, 60% swing |

Presets содержат рецепты параметров, а не аудиофайлы или сторонние сэмплы.

## Архитектура и текущие границы

~~~text
seed + profile + bounded parameters
                 |
                 v
        generator and session model
                 |
                 v
       C11 DSP primitives + C++20 core
                 |
           offline rendering
                 |
          +------+------+
          v             v
       analysis    effects routing
          +------+------+
                 v
          PCM16 WAV + manifest
~~~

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

Desktop-цель регистрируется при наличии Qt 6 Widgets. Если Qt недоступен, используйте сборку переносимого ядра.

## Границы текущего функционала

VentuSample — не real-time DAW, не VST/AU-хост, не облачный аудиосервис и не аппаратный аудиодрайвер. В нём нет живой записи, мониторинга или маршрутизации аудиоустройств. Документированный mastering-анализ ограничен: он не применяет целевые значения громкости и не сертифицирует соответствие EBU R128. Полная песенная таймлайн-секция, автоматическая нарезка transient и специализированный multi-stem экспорт не входят в подтверждённый текущий набор функций.

Ventu Audio Script (.vas) — ограниченный формат для описания поддерживаемых офлайн DSP-планов, а не язык общего назначения и не среда real-time callback.

## Визуальная система

Desktop-интерфейс VentuSample использует **MORA** — общую дизайн-систему Ivan-VHS. Канонические названия тем — **MORA Light** и **MORA Dark**. Изменение темы влияет на оформление рабочей среды, а не на аудиосигнал, параметры рендеринга или экспортированные файлы.

## Документация

[Производственный процесс CRATE](docs/CRATE_PRODUCTION_SUITE.md) · [Creative Session](docs/VENTUSAMPLE_CREATIVE_SESSION_V1.md) · [Quantum Audio Engine](docs/QUANTUM_AUDIO_ENGINE.md) · [MIDI и ресемплинг](docs/MIDI_AND_RESAMPLING.md) · [Плагины](docs/PLUGINS.md) · [Интеграция источников](docs/SOURCE_INTEGRATION.md)

Лицензия: [Apache-2.0](LICENSE).

## Материалы для новых участников

- [Начало работы](GETTING_STARTED.ru.md)
- [Частые вопросы](FAQ.ru.md)


## Локальные многодорожечные проекты

Офлайн-слой собирает независимые дорожки Drums, Bass и Melody, поддерживает дополнительные mono/stereo аудиодорожки и экспортирует отдельные WAV-стемы, общий master и Standard MIDI File type 1. Переносимый пакет .vsp сохраняет рецепт генерации, параметры микшера, позиции клипов, исходные клипы и MIDI-события. Создание проекта, рендеринг, сохранение, открытие и экспорт стемов выполняются локально — без облака, учётной записи и платных кредитов. Подробнее: docs/OFFLINE_MULTITRACK_PROJECTS_V1.md.
