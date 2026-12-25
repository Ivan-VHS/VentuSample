# VentuSample — офлайн-майстерня аудіо та семплів

<!-- README_LANGUAGE_SWITCHER -->
**Мови:** [English](README.md) · [简体中文](README.zh-CN.md) · [Русский](README.ru.md) · [Українська](README.uk.md)
<!-- /README_LANGUAGE_SWITCHER -->
> Мапа проєктів: [єдиний каталог проєктів Ivan-VHS](https://github.com/Ivan-VHS/Reaper/blob/main/docs/IVAN_VHS_PORTFOLIO_INDEX.md).

![VentuSample — Ivan-VHS portfolio hero](docs/uiux/hero.svg)

**IVAN-VHS / IMPERIAL NOIR & GLASS.** Проєкт є частиною інженерного портфеля зі спільною візуальною оболонкою; аудіопродакшн-ідентичність VentuSample та семантика звукових даних залишаються визначальними. [Стандарт бренду портфеля](https://github.com/Ivan-VHS/Reaper/blob/main/docs/IVAN_VHS_PORTFOLIO_BRAND_STANDARD_V1.md).

**Детермінована offline-генерація аудіо, обробка семплів і production-workstation.**


VentuSample — це робоче середовище для процедурної генерації та офлайн-обробки аудіо. Ядро C++20 і DSP-шар C11 створюють та обробляють звук на основі явних параметрів, пресетів і seed. Необов’язковий desktop-інтерфейс Qt 6 допомагає налаштувати сесію, а рендеринг виконується офлайн і створює файли, які можна перевіряти, повторно використовувати та передавати.

[Швидкий старт](#збирання-майстерні) · [Матриця можливостей](docs/FEATURES.md) · [Виробничий процес CRATE](docs/CRATE_PRODUCTION_SUITE.md) · [Hip-hop пресети](examples/hip-hop-presets/README.md) · [Архітектура](docs/ARCHITECTURE.md) · [Документація](docs/README.md) · [English](README.md) · [Русский](README.ru.md) · [简体中文](README.zh-CN.md)

## Створення й обробка звуку

- **Генерація за seed.** Повторюйте підтримувані рендери з тими самими seed, параметрами та одним із 14 документованих процедурних стилів.
- **Побудова груву.** Створюйте лупи, мелодії, ударні, басові партії та набори one-shot із узгодженим таймінгом і контрольованими варіаціями.
- **Налаштування pocket.** Процес CRATE підтримує 60–190 BPM, swing 50–68% і обмежене зміщення snare.
- **Робота з вихідним семплом.** Імпортуйте mono/stereo PCM16 WAV у межах контракту, розміщуйте чотири зрізи й змінюйте висоту тону кроками до ±12 півтонів.
- **Офлайн-обробка.** Створюйте детерміновані DSP-маршрути з обмеженими wet/feedback, контролем RMS, фільтрацією, сатурацією, стереокомпресією та захистом пікового рівня.
- **Аналіз результату.** Переглядайте peak, RMS, crest factor і підтримувані вимірювання integrated LUFS. Integrated LUFS обчислюється лише для файлів тривалістю від 400 мс.
- **Експорт паків.** Створюйте PCM16 WAV-файли з версіонованими маніфестами ventusample.pack та супровідними метаданими.
- **Процес CRATE.** Послідовно працюйте з вихідним матеріалом, нарізкою, pocket, ударними, лупами, аранжуванням, текстурами, маршрутизацією, міксом та експортом.

Обмеження імпорту WAV: mono або stereo PCM16, 8–192 кГц, до 128 MiB і 20 мільйонів кадрів. Поточний обсяг підтримки наведено в [матриці можливостей](docs/FEATURES.md).

## Збирання майстерні

**Вимоги:** CMake 3.21+, компілятор C++20 і компілятор C для DSP-шару C11. Qt 6 Widgets необов’язковий. Для Linux рекомендовано Ninja.

### Desktop-застосунок Qt 6

~~~sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DVENTU_BUILD_DESKTOP=ON -DVENTU_BUILD_TESTS=ON
cmake --build build --parallel 2
ctest --test-dir build --output-on-failure
```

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

Qt 6 workstation надає offline generation, керування вихідними семплами, MIDI export, preset slots, audio-suite dialogs, stochastic routing, plug-in management, output files і generation diagnostics. Окремий Playback Deck додає локальну чергу до 512 файлів, play/pause/stop, попередній/наступний трек, seek, гучність, mute, швидкість, вибір аудіовиходу, shuffle/repeat, M3U, drag-and-drop і waveform-прев'ю PCM16 WAV. Згенеровані WAV можна прослухати безпосередньо у VentuSample.

Offline generation і rendering залишаються детермінованими та незалежними від плеєра. Playback Deck відтворює локальні файли через системний вихід Qt Multimedia; підтримка кодеків залежить від platform backend, а waveform доступний для WAV, які приймає обмежений PCM16 loader. Це не real-time DSP callback, не live recording, не multitrack DAW transport, не VST/AU host, не cloud streaming і не hardware audio driver.

## Вимоги

- CMake 3.21+.
- Компілятори C11 і C++20.
- Git.
- Qt 6 Widgets для optional desktop target.
- Qt 6 Multimedia для Playback Deck; без нього portable core та решта desktop залишаються доступними, але вкладка плеєра не збирається.

## Збирання portable core

Qt не потрібен:

```sh
cmake -S . -B build-core -DCMAKE_BUILD_TYPE=Release -DVENTU_BUILD_DESKTOP=OFF -DVENTU_BUILD_TESTS=ON
cmake --build build-core --parallel
ctest --test-dir build-core --output-on-failure
```

Desktop-ціль реєструється за наявності Qt 6 Widgets. Якщо Qt недоступний, використовуйте збірку переносного ядра.

## Межі поточного функціоналу

VentuSample — не real-time DAW, не VST/AU-хост, не хмарний аудіосервіс і не апаратний аудіодрайвер. Він не надає живого запису, моніторингу чи маршрутизації аудіопристроїв. Документований mastering-аналіз має обмежений обсяг: він не застосовує цільові значення гучності й не сертифікує відповідність EBU R128. Повна пісенна таймлайн-секція, автоматична нарізка transient і спеціалізований multi-stem експорт не належать до підтвердженого поточного набору функцій.

Ventu Audio Script (.vas) — обмежений формат для опису підтримуваних офлайн DSP-планів, а не мова загального призначення чи середовище real-time callback.

## Візуальна система

Desktop-інтерфейс VentuSample використовує **MORA** — спільну дизайн-систему Ivan-VHS. Канонічні назви тем — **MORA Light** і **MORA Dark**. Зміна теми впливає на вигляд робочого середовища, а не на аудіосигнал, параметри рендерингу чи експортовані файли.

## Документація

[Виробничий процес CRATE](docs/CRATE_PRODUCTION_SUITE.md) · [Creative Session](docs/VENTUSAMPLE_CREATIVE_SESSION_V1.md) · [Quantum Audio Engine](docs/QUANTUM_AUDIO_ENGINE.md) · [MIDI та ресемплінг](docs/MIDI_AND_RESAMPLING.md) · [Плагіни](docs/PLUGINS.md) · [Інтеграція джерел](docs/SOURCE_INTEGRATION.md)

Ліцензія: [Apache-2.0](LICENSE).

## Матеріали для нових учасників

- [Початок роботи](GETTING_STARTED.uk.md)
- [Поширені запитання](FAQ.uk.md)


## Локальні багатодоріжкові проєкти

Офлайн-шар створює незалежні доріжки Drums, Bass і Melody, підтримує додаткові mono/stereo аудіодоріжки та експортує окремі WAV-стеми, загальний master і Standard MIDI File type 1. Переносний пакет .vsp зберігає рецепт генерації, параметри мікшера, позиції кліпів, вихідні кліпи та MIDI-події. Створення, рендеринг, збереження, відкриття й експорт стемів працюють локально — без хмари, облікового запису та платних кредитів. Документація: docs/OFFLINE_MULTITRACK_PROJECTS_V1.md.
