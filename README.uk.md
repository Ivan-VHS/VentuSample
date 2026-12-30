# VentuSample: нативна студія семплів і музики

![VentuSample — Ivan-VHS portfolio hero](docs/uiux/hero.svg)

**IVAN-VHS / IMPERIAL NOIR & GLASS.** Проєкти портфеля мають спільну візуальну оболонку; призначення, технічні межі, зрілість і власна ідентичність кожного продукту залишаються визначальними.

**Детермінована offline-генерація аудіо, обробка семплів і production-workstation.**

[English](README.md) · **Українська** · [Русский](README.ru.md) · [简体中文](README.zh-CN.md)

## Можливості

- Нативний графічний інтерфейс на Qt 6 Widgets.
- Ядро на C++20 і C11 для процедурної генерації, роботи із семплами та offline DSP.
- Детерміновані відтворювані стереопатерни для 14 профілів хіп-хопу та суміжних стилів.
- Імпорт WAV PCM16, PCM24 та IEEE Float32 із поділом джерела на 4/8/16/32 фрагменти на такт і транспонуванням на півтони.
- Експорт PCM16 WAV із метаданими peak і RMS.
- Маніфести паків, обмежений аналіз ресурсів і детерміноване порівняння метаданих.
- Необов'язковий локальний музичний рушій на C# для аранжування й рендерингу повних композицій за наявності .NET 10 SDK.

## Технології та вимоги

- CMake 3.21 або новіший.
- Компілятори C++20 і C11.
- Qt 6 Widgets для нативного графічного інтерфейсу.
- .NET 10 SDK для необов'язкового рушія композиції та рендерингу на C#.

Нативне ядро можна збирати і без необов'язкового .NET SDK. Вбудовані ваги нейромереж не постачаються; музичний рушій використовує задокументований процедурний backend.

## Збирання та тести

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

Нативна desktop-ціль вмикається за наявності сумісної інсталяції Qt 6. CMake повідомить, якщо необов'язковий рушій .NET пропущено.

## Межі проєкту

VentuSample відповідає за створення музики, генерацію семплів, offline-синтез і рендеринг аудіо в цій групі проєктів. Інші застосунки можуть використовувати експортоване аудіо або перевірені дані паків без вбудовування другого рушія продакшну.

## Документація

- [Контракт проєкту](docs/UNIFIED_PROJECT_CONTRACT.md)
- [Цілісність ритму й рендерингу](docs/QUALITY_MONOLITH_RHYTHM.md)
- [Приклади хіп-хоп пресетів](examples/hip-hop-presets/README.md)
- [Початок роботи](GETTING_STARTED.md)

## Участь і ліцензія

Дивіться [CONTRIBUTING.md](CONTRIBUTING.md), [SECURITY.md](SECURITY.md) та [LICENSE](LICENSE).
