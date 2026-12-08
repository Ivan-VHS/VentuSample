# VentuSample — офлайн-генератор семплів і DSP-робоча станція

VentuSample створює відтворювані аудіосемпли з явного seed, стилістичних профілів і обмежених параметрів. Переносимий рушій поєднує DSP-шар C11 і аудіоядро C++20 для генерації, slicing, resampling, offline effects та експорту PCM16 WAV. Qt 6 desktop є необов’язковим інтерфейсом, а не real-time DAW чи plugin host.

## Від ідеї до готового семпла

- Генеруйте аудіо детерміновано з seed, профілю та параметрів.
- Імпортуйте обмежені mono/stereo PCM16 WAV, розміщуйте slices і змінюйте висоту на півтони.
- Поєднуйте loops, melody, drums і bass зі спільним timing, swing і контрольованою варіативністю.
- Маршрутизуйте аудіо через offline DSP graph з обмеженнями wet/feedback та peak protection.
- Експортуйте PCM16 WAV і версійовані pack manifests з метаданими джерела та рендеру.
- Генерація працює локально й офлайн; прихованого аудіозахоплення чи фонового мережевого сервісу немає.

## Передбачуваний шлях сигналу

    Seed + profile + parameters
              │
              ▼
    Deterministic generator
              │
              ▼
    C11 DSP layer → C++20 audio core
              │
              ├─ offline effects and analysis
              ▼
    PCM16 WAV assets + versioned pack manifest

VentuSample не є real-time DAW, VST/AU host, cloud service чи апаратним audio driver. Однакові підтримувані входи й seed забезпечують відтворюваність у межах реалізації та формату.

## Збирання майстерні

**Вимоги:** CMake 3.21+, компілятор C11, компілятор C++20 і Git. Qt 6 Widgets необов’язковий для desktop.

Зберіть переносиме ядро без Qt і запустіть тести:

~~~sh
cmake -S . -B build-core -DCMAKE_BUILD_TYPE=Release -DVENTU_BUILD_DESKTOP=OFF -DVENTU_BUILD_TESTS=ON
cmake --build build-core --parallel
ctest --test-dir build-core --output-on-failure
~~~

Необов’язкова desktop-конфігурація з Qt 6:

~~~sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DVENTU_BUILD_DESKTOP=ON -DVENTU_BUILD_TESTS=ON
cmake --build build --parallel 2
ctest --test-dir build --output-on-failure
~~~

У перевіреному mainline запуску 2026-12-08 CI завершився помилкою, тоді як Quality, Repeatability and Native Contract пройшов. Windows desktop build повідомив про помилки компіляції C++ у src/mainwindow.cpp; тому portable core та desktop UI слід перевіряти окремо. Актуальні стани показані у live badges.

## Досліджуйте аудіорушій

- [Матриця можливостей](docs/FEATURES.md) · [CRATE production suite](docs/CRATE_PRODUCTION_SUITE.md)
- [Creative Session v1](docs/VENTUSAMPLE_CREATIVE_SESSION_V1.md) · [Hip-hop preset crate](examples/hip-hop-presets/README.md)
- [Архітектура](docs/ARCHITECTURE.md) · [DSP та resampling](docs/MIDI_AND_RESAMPLING.md)
- [Engineering governance](docs/ENGINEERING_GOVERNANCE_V1.md) · [Індекс документації](docs/README.md)

## Творчий контракт

Детерміновані входи. Обмежена обробка. Явні формати файлів. Офлайн-рендеринг. Без прихованого захоплення, неявного керування пристроями чи фонового мережевого трафіку.

Перед зміною рушія, DSP або pack formats прочитайте [CONTRIBUTING.md](CONTRIBUTING.md). Ліцензія VentuSample — [Apache-2.0](LICENSE).