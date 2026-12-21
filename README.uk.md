# VentuSample

**Детермінована offline-генерація аудіо, обробка семплів і production-workstation.**

VentuSample створює відтворювані лупи, chops, біти та production-матеріали з явного seed, style-профілів і обмежених параметрів. Переносний рушій поєднує DSP-компоненти на C11 і ядро на C++20. За наявності Qt 6 збирається нативна desktop-workstation.

[![CI](https://github.com/Ivan-VHS/VentuSample/actions/workflows/ci.yml/badge.svg?branch=main)](https://github.com/Ivan-VHS/VentuSample/actions/workflows/ci.yml)
[![Quality and repeatability](https://github.com/Ivan-VHS/VentuSample/actions/workflows/quality-repeatability-native.yml/badge.svg?branch=main)](https://github.com/Ivan-VHS/VentuSample/actions/workflows/quality-repeatability-native.yml)
[![CodeQL](https://github.com/Ivan-VHS/VentuSample/actions/workflows/codeql.yml/badge.svg?branch=main)](https://github.com/Ivan-VHS/VentuSample/actions/workflows/codeql.yml)

## Production workflow

Сесія генерації поєднує seed, профіль стилю та обмежені параметри. Рушій рендерить локальні аудіобуфери й експортує файли разом із версіонованими метаданими.

- Генерація melody, drums, bass і фразових варіацій.
- Імпорт обмеженого PCM16 WAV та поділ джерела на чотири зрізи.
- Resampling із кроком у півтон та явним зв’язком pitch/speed.
- Offline-фільтри, saturation, compression і seeded effects routing.
- Аналіз peak, RMS, crest та gated integrated loudness.
- Експорт PCM16 WAV і pack manifest.
- Збереження версіонованих creative-session і preset даних.

CRATE розділяє роботу на Crate, Chop, Pocket, Drum, Loop, Arrangement, Texture, Beat Routing, Mix і Print.

## Музична часова шкала та структура композиції

Ventu тепер містить переносний модуль музичних координат на C++20: 960 тіків на чверть, обмежену карту змінного темпу, зміни розміру, іменовані маркери секцій і двостороннє перетворення музичних тіків в аудіокадри. Це дає змогу планувати довгі форми без примусової прив'язки до одного BPM або розміру.

Це контракт часу, а не твердження про готовий редактор аранжування, автоматичну транскрипцію чи детекцію темпу. Наявний offline-renderer та адресація аудіо за кадрами не змінюються, доки інтеграцію окремо не під'єднають до цієї шкали.

## Audio та file contracts

| Область | Поточний контракт |
|---|---|
| Вхідний WAV | PCM16, mono/stereo, 8–192 kHz, до 128 MiB і 20 млн кадрів |
| Chopping | Чотири зрізи; semitone resampling від -12 до +12 |
| Variation | Явні або похідні seed; phrase turns кожні чотири такти |
| Timing | Спільний swing, snare offset та обмежена micro-humanization |
| Processing | Offline-фільтри, saturation і linked-stereo bus compression |
| Export | PCM16 WAV і pack manifest v2 |
| Analysis | Peak, RMS, crest і gated integrated LUFS |
| Presets | Версіонований JSON-контракт ventusample.preset.v1 |

Integrated LUFS обчислюється для файлів тривалістю від 400 мс. Mastering pass не задає обов’язкової гучності й не заявляє відповідність EBU R128. Процедурні профілі — оригінальні набори параметрів, а не емуляція конкретних артистів або записів.

## Стартові presets

| Файл | Параметри |
|---|---|
| east-coast-pocket-93.json | 93 BPM, 58% swing |
| boom-bap-crate-88.json | 88 BPM, 62% swing |
| g-unit-knock-93.json | 93 BPM, 56% swing |
| golden-era-chop-90.json | 90 BPM, 60% swing |

Presets містять рецепти параметрів, а не аудіофайли чи сторонні семпли.

## Архітектура та поточні межі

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

Qt 6 workstation надає offline generation, керування вихідними семплами, MIDI export, preset slots, audio-suite dialogs, stochastic routing, plug-in management, output files і generation diagnostics.

Поточний audio contract — offline rendering. Цей README не заявляє real-time DAW engine, live recording, VST/AU host, cloud service або hardware audio driver. Багатодоріжковий і real-time workflow слід описувати як реалізований лише після появи transport, track processing, device lifecycle та перевірок у репозиторії.

## Вимоги

- CMake 3.21+.
- Компілятори C11 і C++20.
- Git.
- Qt 6 Widgets для optional desktop target.

## Збирання portable core

Qt не потрібен:

~~~sh
cmake -S . -B build-core -DCMAKE_BUILD_TYPE=Release -DVENTU_BUILD_DESKTOP=OFF -DVENTU_BUILD_TESTS=ON
cmake --build build-core --parallel
ctest --test-dir build-core --output-on-failure
~~~

## Збирання Qt workstation

~~~sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DVENTU_BUILD_DESKTOP=ON -DVENTU_BUILD_TESTS=ON
cmake --build build --parallel 2
ctest --test-dir build --output-on-failure
~~~

Якщо Qt 6 Widgets недоступний, portable core може зібратися без desktop executable.

## CMake options

- VENTU_BUILD_DESKTOP — збирання Qt workstation, якщо знайдено Qt 6.
- VENTU_BUILD_TESTS — тести генератора та контрактів.
- VENTU_ENABLE_SANITIZERS — ASan і UBSan для GCC/Clang.
- REAPER_SOURCE_DIR — явний локальний checkout Reaper для optional expression integration.

Peer-репозиторії автоматично не завантажуються.

## Документація та ліцензія

- [Кінематографічна аранжировка та музична часова шкала v1](docs/CINEMATIC_ARRANGEMENT_V1.md)
- [Архітектура й audio contract](docs/ARCHITECTURE.md)
- [Матриця функцій](docs/FEATURES.md)
- [CRATE production suite](docs/CRATE_PRODUCTION_SUITE.md)
- [Creative Session v1](docs/VENTUSAMPLE_CREATIVE_SESSION_V1.md)
- [DSP, MIDI та resampling](docs/MIDI_AND_RESAMPLING.md)
- [Hip-hop preset collection](examples/hip-hop-presets/README.md)
- [Індекс документації](docs/README.md)
- [Участь](CONTRIBUTING.md)

Ліцензія: [Apache-2.0](LICENSE).

## Матеріали для нових учасників

- [Початок роботи](GETTING_STARTED.uk.md)
- [Поширені запитання](FAQ.uk.md)


## Локальні багатодоріжкові проєкти

Офлайн-шар створює незалежні доріжки Drums, Bass і Melody, підтримує додаткові mono/stereo аудіодоріжки та експортує окремі WAV-стеми, загальний master і Standard MIDI File type 1. Переносний пакет .vsp зберігає рецепт генерації, параметри мікшера, позиції кліпів, вихідні кліпи та MIDI-події. Створення, рендеринг, збереження, відкриття й експорт стемів працюють локально — без хмари, облікового запису та платних кредитів. Документація: docs/OFFLINE_MULTITRACK_PROJECTS_V1.md.
