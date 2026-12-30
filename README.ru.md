# VentuSample: нативная студия семплов и музыки

![VentuSample — Ivan-VHS portfolio hero](docs/uiux/hero.svg)

**IVAN-VHS / IMPERIAL NOIR & GLASS.** Проекты портфеля используют общую визуальную оболочку; назначение, технические границы, зрелость и собственная идентичность каждого продукта остаются определяющими.

**Детерминированная offline-генерация аудио, обработка сэмплов и production-workstation.**

[English](README.md) · [Українська](README.uk.md) · **Русский** · [简体中文](README.zh-CN.md)

## Возможности

- Нативный графический интерфейс на Qt 6 Widgets.
- Ядро на C++20 и C11 для процедурной генерации, работы с семплами и offline DSP.
- Детерминированные воспроизводимые стереопаттерны для 14 профилей хип-хопа и смежных стилей.
- Импорт WAV PCM16, PCM24 и IEEE Float32 с разделением источника на 4/8/16/32 фрагмента на такт и транспонированием на полутоны.
- Экспорт PCM16 WAV с метаданными peak и RMS.
- Манифесты паков, ограниченный анализ ресурсов и детерминированное сравнение метаданных.
- Необязательный локальный музыкальный движок на C# для аранжировки и рендеринга полных композиций при наличии .NET 10 SDK.

## Технологии и требования

- CMake 3.21 или новее.
- Компиляторы C++20 и C11.
- Qt 6 Widgets для нативного графического интерфейса.
- .NET 10 SDK для необязательного движка композиции и рендеринга на C#.

Нативное ядро можно собирать без необязательного .NET SDK. Встроенные веса нейросетей не поставляются; музыкальный движок использует документированный процедурный backend.

## Сборка и тесты

Ventu теперь содержит переносимый модуль музыкальных координат на C++20: 960 тиков на четверть, ограниченную карту переменного темпа, смены размера, именованные маркеры секций и двустороннее преобразование музыкальных тиков в аудиокадры. Это позволяет планировать длинные формы без принудительной привязки к одному BPM или размеру.

Это контракт времени, а не заявление о готовом редакторе аранжировки, автоматической транскрипции или детекции темпа. Существующий offline-renderer и адресация аудио по кадрам не меняются, пока интеграция отдельно не подключит эту шкалу.

## Audio и file contracts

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

~~~sh
cmake -S . -B build-core -DCMAKE_BUILD_TYPE=Release -DVENTU_BUILD_DESKTOP=OFF -DVENTU_BUILD_TESTS=ON
cmake --build build-core --parallel
ctest --test-dir build-core --output-on-failure
~~~

## Сборка Qt workstation

~~~sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DVENTU_BUILD_DESKTOP=ON -DVENTU_BUILD_TESTS=ON
cmake --build build --parallel 2
ctest --test-dir build --output-on-failure
~~~

Нативная desktop-цель включается при наличии совместимой установки Qt 6. CMake сообщит, если необязательный .NET-движок пропущен.

## Границы проекта

VentuSample отвечает за музыкальное производство, генерацию семплов, offline-синтез и рендеринг аудио в этой группе проектов. Другие приложения могут использовать экспортированное аудио или проверенные данные паков без встраивания второго движка продакшна.

## Документация

- [Контракт проекта](docs/UNIFIED_PROJECT_CONTRACT.md)
- [Целостность ритма и рендеринга](docs/QUALITY_MONOLITH_RHYTHM.md)
- [Примеры хип-хоп-пресетов](examples/hip-hop-presets/README.md)
- [Начало работы](GETTING_STARTED.md)

## Участие и лицензия

См. [CONTRIBUTING.md](CONTRIBUTING.md), [SECURITY.md](SECURITY.md) и [LICENSE](LICENSE).
