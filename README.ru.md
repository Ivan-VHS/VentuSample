![Ivan-VHS / VentuSample](assets/ivan-vhs-brand.svg)

# VentuSample

**От seed к звуку. Каждый рендер воспроизводим.**

VentuSample — офлайн-рабочая станция для создания сэмплов, предназначенная для битмейкеров и саунд-дизайнеров. Seed, звуковой профиль и явные параметры управляют детерминированной генерацией, редактированием сэмплов и DSP. Результат — ограниченные stereo PCM16 WAV-материалы с версионируемым manifest пакета, а не live-аудиосессия.

**Для кого:** продюсеры, которым нужны управляемые исходные материалы, повторяемые вариации и переносимые sample packs.

**Основной цикл:** `Seed → Форма → Рендер`

[Быстрый старт](#сборка-рабочей-станции) · [Матрица возможностей](docs/FEATURES.md) · [Hip-hop preset crate](examples/hip-hop-presets/README.md) · [CRATE production suite](docs/CRATE_PRODUCTION_SUITE.md) · [Архитектура](docs/ARCHITECTURE.md)

[English](README.md) · [Русский](README.ru.md) · [Українська](README.uk.md) · [简体中文](README.zh-CN.md)

---

## Создавай сэмплы с полным контролем

- **Генерация по seed.** Повторяй рендер по явным seed, параметрам и одному из 14 встроенных процедурных стилевых профилей.
- **Обработка исходника.** Импортируй mono/stereo PCM16 WAV в заданных пределах, размещай четыре среза и меняй высоту тона с шагом в полутон.
- **Построение грува.** Сочетай loop, melody, drums и bass с общей сеткой времени, swing и контролируемыми вариациями.
- **Офлайн-обработка.** Направляй аудио через ограниченные DSP-графы с явными пределами wet/feedback, контролем RMS и защитой sample peak.
- **Экспорт переносимых пакетов.** Сохраняй PCM16 WAV и версионируемые manifests с метриками и метаданными источника.
- **Работа через desktop или core.** Интерфейс Qt 6 Widgets необязателен; portable engine собирается без него.

Процедурные профили — оригинальные паттерны и отправные точки саунд-дизайна, а не эмуляции конкретных артистов или записей.

## Состояние реализации

| Область | Статус | Граница |
|---|---|---|
| Seeded generation, ограниченный PCM16 WAV workflow, редактирование четырёх срезов, semitone resampling, обмен pack и offline DSP | `DONE` | Только офлайн-рендеринг |
| Qt 6 Widgets desktop target и genre-contract v1 | `PARTIAL` | Сборка desktop зависит от Qt/CI; genre-проверки advisory или opt-in |
| Real-time DAW, VST/AU hosting, live audio capture и автоматическое распознавание жанра | Не поставляются | Не входят в текущий engine |

Genre envelope оценивает заданные ограничения, но не распознаёт жанр автоматически. Офлайн-мастеринг включается явно и не заявляет соответствие LUFS/EBU R128. См. [матрицу возможностей](docs/FEATURES.md) и [сигнальный путь мастеринг-обработки](docs/MASTERING.md).

## Сборка рабочей станции

Требуются CMake 3.21+, компилятор C++20 и компилятор C для DSP-слоя C11. Qt 6 Widgets необязателен.

Сборка с desktop-целью при наличии Qt:

```sh
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DVENTU_BUILD_DESKTOP=ON -DVENTU_BUILD_TESTS=ON
cmake --build build --parallel 2
ctest --test-dir build --output-on-failure
```

Сборка portable core без Qt:

```sh
cmake -S . -B build-core -DCMAKE_BUILD_TYPE=Release -DVENTU_BUILD_DESKTOP=OFF -DVENTU_BUILD_TESTS=ON
cmake --build build-core --parallel
ctest --test-dir build-core --output-on-failure
```

## Сигнальный путь

`Seed + Profile + Parameters → Generator → C11 DSP / C++20 Core → PCM16 WAV + Pack Manifest`

Рендеринг выполняется офлайн. Desktop настраивает и показывает workflow, но не превращает VentuSample в real-time host. Аудиопроцесс не выполняет фоновый захват, сетевую телеметрию или неявную загрузку native-библиотек.

## Частые вопросы

**VentuSample — это DAW или VST/AU host?** Нет. Он генерирует, редактирует и обрабатывает аудио офлайн.

**Можно ли повторить рендер?** Генератор использует явные seed и параметры, поэтому одинаковые заданные входы воспроизводят соответствующий материал.

**Genre validation автоматически распознаёт музыку?** Нет. Genre contract оценивает заданные ограничения и поддерживает advisory- или opt-in strict-проверку.

**Можно ли использовать сторонние сэмплы?** Ответственность за права на импортируемые источники лежит на пользователе. См. [интеграцию источников и лицензирование](docs/SOURCE_INTEGRATION.md).

## Документация и участие

Изучите [матрицу возможностей](docs/FEATURES.md), [Sound Truth Duties](docs/SOUND_TRUTH_DUTIES_V1.md), [hip-hop preset crate](examples/hip-hop-presets/README.md), [Quantum Audio Engine](docs/QUANTUM_AUDIO_ENGINE.md), [MIDI и resampling](docs/MIDI_AND_RESAMPLING.md) и [индекс документации](docs/README.md).

Перед изменением engine или форматов pack прочитайте [CONTRIBUTING.md](CONTRIBUTING.md). VentuSample распространяется по [Apache-2.0](LICENSE).

**Творческий контракт:** детерминированные входы, ограниченная обработка, явные форматы, офлайн-рендеринг.
