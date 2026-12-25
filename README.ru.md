# VentuSample — офлайн-мастерская аудио и сэмплов

<!-- README_LANGUAGE_SWITCHER -->
**Языки:** [English](README.md) · [简体中文](README.zh-CN.md) · [Русский](README.ru.md) · [Українська](README.uk.md)
<!-- /README_LANGUAGE_SWITCHER -->
> Карта проектов: [единый каталог проектов Ivan-VHS](https://github.com/Ivan-VHS/Reaper/blob/main/docs/IVAN_VHS_PORTFOLIO_INDEX.md).

![VentuSample — Ivan-VHS portfolio hero](docs/uiux/hero.svg)

![Скриншот настольного интерфейса VentuSample Studio](assets/screenshots/ventusample-studio.png)

> Превью текущего интерфейса Studio.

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

## Ventu DAW v1: многодорожечный workflow

Вкладка Ventu DAW добавляет к генератору workflow с подключёнными аудиоустройствами:

- Создание audio tracks и buses; импорт ограниченных PCM16 WAV как timeline clips.
- Несколько takes на одном clip и выбор активного take.
- Воспроизведение arrangement через явно выбранное output device; input/output выбираются отдельно.
- Arm аудиодорожки и запись нового take с выбранного input. Запись начинается только после явного запуска transport пользователем.
- Управление channel gain, pan, mute, solo, record arm и output-bus routing; master gain и peak/RMS meters.
- Печать общего project mix в PCM16 WAV через связанный true-peak offline mastering path.
- Необязательные native VST3 audio effects и редактирование normalized parameters при включённом host с официальным Steinberg SDK.

Портативный C++20 project graph также поддерживает pre/post-fader sends, gain/pan automation lanes, упорядоченные track/master insert chains и отчёты processor latency/tail. Текущий desktop mixer показывает основные channel controls; редакторы send и automation пока остаются будущей UI-работой.

### Границы V1

Это реальная, но ограниченная основа DAW, а не заявление о parity с существующими workstation. В текущем desktop UI ещё нет project save/load и crash recovery, undo/redo, waveform rendering/editing, drag/trim/fades для clips, grid/snap, loop/punch regions, MIDI playback/recording/instruments, piano roll, редакторов send/automation lanes, встраивания native VST3 editor, persistence plug-in state, automatic plug-in delay compensation, sidechain/multi-bus layouts или high-quality sample-rate conversion.

DAW import использует существующий bounded PCM16 WAV loader; clips в одной session пока должны иметь общую sample rate. Audio-device adapter заранее выделяет фиксированные blocks и не выполняет файловую/UI работу в QIODevice methods, однако Qt и OS audio backends не сертифицированы как hard-real-time. Plug-ins выполняют native code in-process; загружать следует только доверенные модули.

## Генерация и audio/file contracts

Генератор сочетает seed, style profile и ограниченные параметры, создавая локальные audio files и versioned pack metadata. В рамках одной и той же поддерживаемой реализации одинаковые входные данные и seed предназначены для воспроизводимого результата.

Production workflow включает вариации melody/drums/bass/phrases; Composition Rework на 4/8/16 bars; импорт PCM16 WAV и нарезку на четыре slices; semitone resampling; Music DNA analysis; перестройку источника на детерминированной MPC grid; offline filters/saturation/compression/seeded effects routing; level analysis и экспорт PCM16 WAV с manifest.

| Область | Текущий контракт |
|---|---|
| Generator source WAV | PCM16, mono/stereo, 8–192 kHz, до 128 MiB и 20M frames |
| DAW source clips | Ограниченный PCM16 WAV через существующий loader; clips одной session используют sample rate проекта |
| Chopping | Четыре slices, semitone resampling от -12 до +12 |
| Variation | Явный или производный seed; phrase turns каждые четыре bars |
| Timing | Общий drum/melody swing, snare offset и ограниченный micro-humanization |
| Processing | Offline generator DSP; DAW track/bus insert graph |
| Export | PCM16 generator packs + manifest v2; DAW offline master print |
| Analysis | Peak, RMS, crest, gated integrated LUFS; offline mastering report содержит interpolated true peak и limiter reduction |
| Presets | Versioned JSON contract `ventusample.preset.v1` |

Integrated LUFS рассчитывается для generator outputs длительностью не менее 400 ms. Offline DAW master print использует linked true-peak limiting, но пока не предоставляет configurable programme-loudness target workflow и не заявляет соответствие EBU R128 programme compliance. Procedural profiles — оригинальные patterns, а не имитация конкретного исполнителя или записи.

## Стартовые пресеты

CRATE workflow разделяет работу на Crate, Chop, Pocket, Drum, Loop, Arrangement, Texture, Beat Routing, Mix и Print. В комплект входят четыре starter preset:

| Файл | Профиль |
|---|---|
| east-coast-pocket-93.json | 93 BPM, 58% swing |
| boom-bap-crate-88.json | 88 BPM, 62% swing |
| g-unit-knock-93.json | 93 BPM, 56% swing |
| golden-era-chop-90.json | 90 BPM, 60% swing |

Presets содержат parameter recipes, а не аудиофайлы или сторонние samples.

## Архитектура и сборка

```text
Generator:
seed + bounded parameters -> deterministic renderer -> offline DSP -> WAV + manifest

DAW:
WAV clips + takes -> track graph -> buses / sends / inserts -> master -> device output
                                                       -> offline bounce -> mastering -> PCM16 WAV
```

Портативный C++20 DAW graph не зависит от Qt. Desktop application владеет Qt Multimedia device adapter и UI. VST3 host — явно включаемая цель; он не является скрытой зависимостью, а Steinberg SDK не скачивается автоматически.

Требования: CMake 3.21+, C11 и C++20 компиляторы; Qt 6 Widgets/Multimedia для desktop DAW; официальный Steinberg VST3 SDK нужен только для необязательного native host.

Portable core:

```sh
cmake --preset portable-release
cmake --build --preset portable-release --parallel 2
ctest --preset portable-release
```

Qt workstation:

```sh
cmake --preset desktop-release
cmake --build --preset desktop-release --parallel 2
ctest --preset desktop-release
```

При отсутствии Qt Multimedia portable engine можно собрать, но DAW tab будет исключён из desktop target.

Необязательный VST3 host требует локально установленный официальный SDK:

```sh
cmake -S . -B build-vst3 -DVENTU_BUILD_DESKTOP=ON -DVENTU_BUILD_VST3_HOST=ON -DVENTU_VST3_SDK_ROOT=/path/to/VST3_SDK
cmake --build build-vst3 --parallel 2
```

Текущий VST3 adapter поддерживает audio-effect classes, одну основную mono/stereo audio bus, Float32 processing и normalized parameter updates. Он пока не поддерживает instruments, MIDI events, sidechain/multi-bus layouts, окна vendor editor или сохранение plug-in state. Плагины — native executable code, поэтому им нужно доверять.

## Установка, релизы и документация

Установка Workstation или отдельного компонента:

```sh
python .ivhs-package-manager/installer.py
python .ivhs-package-manager/installer.py list
python .ivhs-package-manager/installer.py install <package-id> --target ~/Applications/VentuSample
python .ivhs-package-manager/installer.py verify --target ~/Applications/VentuSample
```

Отсутствующие зависимости CMake/Qt останавливают установку. Windows x64 release workflow требует точный tag `vX.Y.Z` и явное подтверждение; он собирает и проверяет `VentuSample-windows-x64.zip` вместе с `SHA256SUMS.txt`, затем создаёт draft release для ручной проверки. На 2026-12-22 Releases содержал только `preview-2026-12-04` без application assets; Windows ZIP не был доступен для скачивания.

Документация: [DAW Engine v1](docs/DAW_ENGINE_V1.md), [VST3 host contract](docs/VST3_PLATFORM_V1.md), [feature matrix](docs/FEATURES.md), [CRATE production suite](docs/CRATE_PRODUCTION_SUITE.md), [Creative Session v1](docs/VENTUSAMPLE_CREATIVE_SESSION_V1.md), [DSP/MIDI/resampling](docs/MIDI_AND_RESAMPLING.md), [generation provider policy](docs/GENERATION_PROVIDER_POLICY.md), [documentation index](docs/README.md), [COMMAND_DECK.md](COMMAND_DECK.md).

VentuSample распространяется по [Apache-2.0](LICENSE). Перед изменением генерации, DSP, preset schemas или pack formats прочитай [CONTRIBUTING.md](CONTRIBUTING.md).
