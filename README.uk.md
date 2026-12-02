![Ivan-VHS / VentuSample](assets/ivan-vhs-brand.svg)

# VentuSample

**Від seed до звуку. Кожен рендер відтворюваний.**

VentuSample — офлайн-робоча станція для створення семплів, призначена для бітмейкерів і саунд-дизайнерів. Seed, звуковий профіль і явні параметри керують детермінованою генерацією, редагуванням семплів і DSP. Результат — обмежені stereo PCM16 WAV-матеріали з версіонованим manifest пакета, а не live-аудіосесія.

**Для кого:** продюсери, яким потрібні керовані вихідні матеріали, повторювані варіації та переносні sample packs.

**Основний цикл:** `Seed → Форма → Рендер`

[Швидкий старт](#збирання-робочої-станції) · [Матриця можливостей](docs/FEATURES.md) · [Hip-hop preset crate](examples/hip-hop-presets/README.md) · [CRATE production suite](docs/CRATE_PRODUCTION_SUITE.md) · [Архітектура](docs/ARCHITECTURE.md)

[English](README.md) · [Русский](README.ru.md) · [Українська](README.uk.md) · [简体中文](README.zh-CN.md)

---

## Створюй семпли з повним контролем

- **Генерація за seed.** Повторюй рендер за явними seed, параметрами й одним із 14 вбудованих процедурних стильових профілів.
- **Формування вихідного матеріалу.** Імпортуй mono/stereo PCM16 WAV у визначених межах, розміщуй чотири зрізи й змінюй висоту тону з кроком у півтон.
- **Побудова груву.** Поєднуй loop, melody, drums і bass зі спільною часовою сіткою, swing та контрольованими варіаціями.
- **Офлайн-обробка.** Спрямовуй аудіо через обмежені DSP-графи з явними межами wet/feedback, контролем RMS і захистом sample peak.
- **Експорт переносних паків.** Зберігай PCM16 WAV і версіоновані manifests із метриками та метаданими джерела.
- **Desktop або core.** Інтерфейс Qt 6 Widgets необов’язковий; portable engine збирається без нього.

Процедурні профілі — оригінальні патерни й початкові точки саунд-дизайну, а не емуляції конкретних артистів або записів.

## Стан реалізації

| Напрям | Статус | Межа |
|---|---|---|
| Seeded generation, обмежений PCM16 WAV workflow, редагування чотирьох зрізів, semitone resampling, обмін pack та offline DSP | `DONE` | Лише офлайн-рендеринг |
| Qt 6 Widgets desktop target і genre-contract v1 | `PARTIAL` | Збирання desktop залежить від Qt/CI; genre-перевірки advisory або opt-in |
| Real-time DAW, VST/AU hosting, live audio capture та автоматичне розпізнавання жанру | Не постачаються | Не входять до поточного engine |

Genre envelope оцінює задані обмеження, але не розпізнає жанр автоматично. Офлайн-мастеринг вмикається явно й не заявляє відповідність LUFS/EBU R128. Див. [матрицю можливостей](docs/FEATURES.md) та [сигнальний шлях мастеринг-обробки](docs/MASTERING.md).

## Збирання робочої станції

Потрібні CMake 3.21+, компілятор C++20 та компілятор C для DSP-шару C11. Qt 6 Widgets необов’язковий.

Збирання з desktop-ціллю за наявності Qt:

```sh
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DVENTU_BUILD_DESKTOP=ON -DVENTU_BUILD_TESTS=ON
cmake --build build --parallel 2
ctest --test-dir build --output-on-failure
```

Збирання portable core без Qt:

```sh
cmake -S . -B build-core -DCMAKE_BUILD_TYPE=Release -DVENTU_BUILD_DESKTOP=OFF -DVENTU_BUILD_TESTS=ON
cmake --build build-core --parallel
ctest --test-dir build-core --output-on-failure
```

## Сигнальний шлях

`Seed + Profile + Parameters → Generator → C11 DSP / C++20 Core → PCM16 WAV + Pack Manifest`

Рендеринг виконується офлайн. Desktop налаштовує та показує workflow, але не перетворює VentuSample на real-time host. Аудіотракт не виконує фонового захоплення, мережевої телеметрії або неявного завантаження native-бібліотек.

## Поширені запитання

**VentuSample — це DAW або VST/AU host?** Ні. Він генерує, редагує та обробляє аудіо офлайн.

**Чи можна повторити рендер?** Генератор використовує явні seed і параметри, тому однакові визначені входи відтворюють відповідний матеріал.

**Genre validation автоматично розпізнає музику?** Ні. Genre contract оцінює задані обмеження й підтримує advisory- або opt-in strict-перевірку.

**Чи можна використовувати сторонні семпли?** Відповідальність за права на імпортовані джерела лежить на користувачі. Див. [інтеграцію джерел і ліцензування](docs/SOURCE_INTEGRATION.md).

## Документація та участь

Перегляньте [матрицю можливостей](docs/FEATURES.md), [Sound Truth Duties](docs/SOUND_TRUTH_DUTIES_V1.md), [hip-hop preset crate](examples/hip-hop-presets/README.md), [Quantum Audio Engine](docs/QUANTUM_AUDIO_ENGINE.md), [MIDI та resampling](docs/MIDI_AND_RESAMPLING.md) й [індекс документації](docs/README.md).

Перед змінами engine або форматів pack прочитайте [CONTRIBUTING.md](CONTRIBUTING.md). VentuSample поширюється за [Apache-2.0](LICENSE).

**Творчий контракт:** детерміновані входи, обмежена обробка, явні формати, офлайн-рендеринг.
