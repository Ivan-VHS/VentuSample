# VentuSample — офлайн-генератор сэмплов и DSP-рабочая станция

VentuSample создаёт воспроизводимые аудиосэмплы из явного seed, стилевых профилей и ограниченных параметров. Переносимый движок объединяет DSP-слой C11 и аудиоядро C++20 для генерации, slicing, resampling, offline effects и экспорта PCM16 WAV. Qt 6 desktop — необязательный интерфейс, а не real-time DAW или plugin host.

## От идеи до готового сэмпла

- Генерируйте аудио детерминированно из seed, профиля и параметров.
- Импортируйте ограниченные mono/stereo PCM16 WAV, размещайте slices и меняйте высоту на полутоны.
- Объединяйте loops, melody, drums и bass с общим timing, swing и контролируемой вариативностью.
- Маршрутизируйте аудио через offline DSP graph с ограничениями wet/feedback и peak protection.
- Экспортируйте PCM16 WAV и версионированные pack manifests с метаданными источника и рендера.
- Генерация работает локально и офлайн; скрытого аудиозахвата и фонового сетевого сервиса нет.

## Предсказуемый путь сигнала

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

VentuSample не является real-time DAW, VST/AU host, cloud service или аппаратным audio driver. Одинаковые поддерживаемые входы и seed обеспечивают воспроизводимость в пределах реализации и формата.

## Сборка мастерской

**Требования:** CMake 3.21+, компилятор C11, компилятор C++20 и Git. Qt 6 Widgets необязателен для desktop.

Соберите переносимое ядро без Qt и запустите тесты:

~~~sh
cmake -S . -B build-core -DCMAKE_BUILD_TYPE=Release -DVENTU_BUILD_DESKTOP=OFF -DVENTU_BUILD_TESTS=ON
cmake --build build-core --parallel
ctest --test-dir build-core --output-on-failure
~~~

Необязательная desktop-конфигурация с Qt 6:

~~~sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DVENTU_BUILD_DESKTOP=ON -DVENTU_BUILD_TESTS=ON
cmake --build build --parallel 2
ctest --test-dir build --output-on-failure
~~~

В проверенном mainline запуске 2026-12-08 CI завершился ошибкой, тогда как Quality, Repeatability and Native Contract прошёл. Windows desktop build сообщил об ошибках компиляции C++ в src/mainwindow.cpp; поэтому portable core и desktop UI следует проверять отдельно. Актуальные статусы показаны в live badges.

## Исследуйте аудиодвижок

- [Матрица возможностей](docs/FEATURES.md) · [CRATE production suite](docs/CRATE_PRODUCTION_SUITE.md)
- [Creative Session v1](docs/VENTUSAMPLE_CREATIVE_SESSION_V1.md) · [Hip-hop preset crate](examples/hip-hop-presets/README.md)
- [Архитектура](docs/ARCHITECTURE.md) · [DSP и resampling](docs/MIDI_AND_RESAMPLING.md)
- [Engineering governance](docs/ENGINEERING_GOVERNANCE_V1.md) · [Индекс документации](docs/README.md)

## Творческий контракт

Детерминированные входы. Ограниченная обработка. Явные форматы файлов. Офлайн-рендеринг. Без скрытого захвата, неявного управления устройствами и фонового сетевого поведения.

Перед изменением движка, DSP или pack formats прочитайте [CONTRIBUTING.md](CONTRIBUTING.md). Лицензия VentuSample — [Apache-2.0](LICENSE).