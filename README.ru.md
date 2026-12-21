# VentuSample

**Детерминированная offline-генерация аудио, обработка сэмплов и production-workstation.**

VentuSample создаёт повторяемые лупы, chops, биты и production-материалы из явного seed, style-профилей и ограниченных параметров. Переносимый движок объединяет DSP-компоненты на C11 и ядро на C++20. При наличии Qt 6 собирается нативная desktop-workstation.

[![CI](https://github.com/Ivan-VHS/VentuSample/actions/workflows/ci.yml/badge.svg?branch=main)](https://github.com/Ivan-VHS/VentuSample/actions/workflows/ci.yml)
[![Quality and repeatability](https://github.com/Ivan-VHS/VentuSample/actions/workflows/quality-repeatability-native.yml/badge.svg?branch=main)](https://github.com/Ivan-VHS/VentuSample/actions/workflows/quality-repeatability-native.yml)
[![CodeQL](https://github.com/Ivan-VHS/VentuSample/actions/workflows/codeql.yml/badge.svg?branch=main)](https://github.com/Ivan-VHS/VentuSample/actions/workflows/codeql.yml)

## Production workflow

Сессия генерации объединяет seed, профиль стиля и ограниченные параметры. Движок рендерит локальные аудиобуферы и экспортирует файлы вместе с версионированными метаданными.

- Генерация melody, drums, bass и вариаций на уровне фраз.
- Импорт ограниченного PCM16 WAV и разделение источника на четыре среза.
- Resampling с шагом в полутон и явной связью pitch/speed.
- Offline-фильтры, saturation, compression и seeded effects routing.
- Анализ peak, RMS, crest и gated integrated loudness.
- Экспорт PCM16 WAV и pack manifest.
- Сохранение версионированных creative-session и preset данных.

CRATE разделяет работу на Crate, Chop, Pocket, Drum, Loop, Arrangement, Texture, Beat Routing, Mix и Print.

## Музыкальная временная шкала и структура композиции

Ventu теперь содержит переносимый модуль музыкальных координат на C++20: 960 тиков на четверть, ограниченную карту переменного темпа, смены размера, именованные маркеры секций и двустороннее преобразование музыкальных тиков в аудиокадры. Это позволяет планировать длинные формы без принудительной привязки к одному BPM или размеру.

Временная шкала теперь используется офлайн-моделью проекта как общий контракт музыкальных координат. Первый интегрированный workflow выравнивает дорожки генератора по BPM, числу тактов и sample rate, сохраняет позиции клипов и MIDI-события и печатает отдельные стемы. Автоматическая транскрипция и детекция темпа не заявляются.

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

Qt 6 workstation предоставляет offline generation, управление исходными сэмплами, MIDI export, preset slots, audio-suite dialogs, stochastic routing, plug-in management, output files и generation diagnostics.

Текущий audio contract — offline rendering. Этот README не заявляет real-time DAW engine, live recording, VST/AU host, cloud service или hardware audio driver. Многодорожечный и real-time workflow следует описывать как реализованный только после появления transport, track processing, device lifecycle и проверок в репозитории.

## Требования

- CMake 3.21+.
- Компиляторы C11 и C++20.
- Git.
- Qt 6 Widgets для optional desktop target.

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

Если Qt 6 Widgets недоступен, portable core может собраться без desktop executable.

## CMake options

- VENTU_BUILD_DESKTOP — сборка Qt workstation, если Qt 6 найден.
- VENTU_BUILD_TESTS — тесты генератора и контрактов.
- VENTU_ENABLE_SANITIZERS — ASan и UBSan для GCC/Clang.
- REAPER_SOURCE_DIR — явный локальный checkout Reaper для optional expression integration.

Peer-репозитории автоматически не загружаются.

## Документация и лицензия

- [Кинематографическая аранжировка и музыкальная временная шкала v1](docs/CINEMATIC_ARRANGEMENT_V1.md)
- [Архитектура и audio contract](docs/ARCHITECTURE.md)
- [Матрица функций](docs/FEATURES.md)
- [CRATE production suite](docs/CRATE_PRODUCTION_SUITE.md)
- [Creative Session v1](docs/VENTUSAMPLE_CREATIVE_SESSION_V1.md)
- [DSP, MIDI и resampling](docs/MIDI_AND_RESAMPLING.md)
- [Hip-hop preset collection](examples/hip-hop-presets/README.md)
- [Индекс документации](docs/README.md)
- [Участие](CONTRIBUTING.md)

Лицензия: [Apache-2.0](LICENSE).

## Материалы для новых участников

- [Начало работы](GETTING_STARTED.ru.md)
- [Частые вопросы](FAQ.ru.md)


## Локальные многодорожечные проекты

Офлайн-слой собирает независимые дорожки Drums, Bass и Melody, поддерживает дополнительные mono/stereo аудиодорожки и экспортирует отдельные WAV-стемы, общий master и Standard MIDI File type 1. Переносимый пакет .vsp сохраняет рецепт генерации, параметры микшера, позиции клипов, исходные клипы и MIDI-события. Создание проекта, рендеринг, сохранение, открытие и экспорт стемов выполняются локально — без облака, учётной записи и платных кредитов. Подробнее: docs/OFFLINE_MULTITRACK_PROJECTS_V1.md.
