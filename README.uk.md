# VentuSample: нативна студія семплів і музики

![VentuSample — Ivan-VHS portfolio hero](docs/uiux/hero.svg)

**IVAN-VHS / IMPERIAL NOIR & GLASS.** Проєкти портфеля мають спільну візуальну оболонку; призначення, технічні межі, зрілість і власна ідентичність кожного продукту залишаються визначальними.

**Створи звук. Зафіксуй вхідні параметри. Відрендери офлайн. Повтори результат.**

VentuSample — робоча станція для детермінованої генерації семплів та офлайн-обробки аудіо. Seed, профіль і набір параметрів керують нативним DSP-шаром C11 та аудіоядром C++20; рушій створює обмежені PCM16 WAV-файли й версіоновані маніфести паків. Необов’язковий інтерфейс Qt 6 налаштовує процес, але не перетворює рушій на систему реального часу.

[Збирання та запуск](#збирання-та-перевірка) · [Матриця можливостей](docs/FEATURES.md) · [Архітектура](docs/ARCHITECTURE.md) · [Creative Session](docs/VENTUSAMPLE_CREATIVE_SESSION_V1.md) · [Виробничий набір CRATE](docs/CRATE_PRODUCTION_SUITE.md) · [Набір пресетів](examples/hip-hop-presets/README.md) · [Покажчик документації](docs/README.md)

## Можливості

- **Відтворювана генерація.** Seed, параметри та вбудовані процедурні профілі дають змогу повторювати підтримувані рендери.
- **Робота з вихідним аудіо.** Імпорт обмежених mono/stereo PCM16 WAV, розмітка зрізів і ресемплінг за півтонами.
- **Побудова груву.** Поєднання лупів, мелодії, ударних і басу зі спільною часовою сіткою, swing і контрольованою варіативністю.
- **Офлайн-обробка.** DSP-графи з явними межами wet/feedback, контролем RMS і захистом за sample peak.
- **Експорт активів.** Запис PCM16 WAV, версіонованих маніфестів, метрик і метаданих джерел.
- **Опис творчої сесії.** Модель Creative Session v1 фіксує seed, пресет, таймінг, хеші джерел, ідентифікатори ліцензій і послідовність операцій. Автоматичне захоплення стану й збереження UI залишаються окремими завданнями реалізації.
- **Необов’язковий desktop.** Застосунок Qt 6 Widgets можна підключити окремо; переносне ядро збирається без Qt.

## Формати та межі виконання

| Поверхня | Контракт | Межа |
|---|---|---|
| Пресети | `ventusample.preset.v1` | Налаштування, перевірені схемою |
| Обмін паками | `ventusample.pack.v1` / `v2` | JSON-маніфест і WAV-активи |
| Результат рендеру | RIFF PCM16 stereo WAV | Обмежений локальний запис із peak/RMS-метаданими |
| Аудіосценарії | Ventu Audio Script v1 (`.vas`) | Декларативний план офлайн DSP-ланцюга, не універсальне середовище виконання |
| Плагіни | Нативний офлайн DSP-граф | Без realtime-хостингу VST/AU |

VentuSample — не DAW, не realtime-аудіорушій, не VST/AU-хост, не хмарний рендерер і не апаратний аудіодрайвер. Він не записує звук у фоні, не керує пристроями неявно та не надсилає фонову мережеву телеметрію.

## Збирання та перевірка

**Вимоги:** CMake 3.21+, компілятор C++20 та компілятор C для DSP-шару C11. Qt 6 Widgets необов’язковий. На Linux рекомендовано Ninja.

Збирання desktop за наявності Qt 6:

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DVENTU_BUILD_DESKTOP=ON -DVENTU_BUILD_TESTS=ON
cmake --build build --parallel 2
ctest --test-dir build --output-on-failure
```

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

Ціль desktop створюється лише за наявності Qt 6 Widgets. Збирання core-only є переносною базовою конфігурацією. Канонічний процес розробки описано в [CONTRIBUTING.md](CONTRIBUTING.md).

## Інтерфейс VentuSample Studio

Зображення — знімок інтерфейсу VentuSample Studio. Схему робочого процесу наведено як додатковий візуальний матеріал; вона не означає наявності realtime-відтворення чи хостингу зовнішніх плагінів.

![Знімок інтерфейсу VentuSample Studio](assets/screenshots/ventusample-studio.png)

![Робочий процес офлайн-виробництва VentuSample](assets/readme/workflow.svg)

## Архітектура та свідчення

Шлях обробки даних фіксований і прозорий:

```text
Seed + профіль + параметри
          |
          v
Детермінований генератор
          |
          v
Офлайн DSP-шар C11
          |
          v
Аудіоядро C++20
          |
          +------> PCM16 WAV-файли
          |
          +------> Версіонований маніфест паку
```

Необов’язковий інтерфейс Qt налаштовує входи та показує результати; він не володіє семантикою рендеру. [Архітектура](docs/ARCHITECTURE.md), [матриця можливостей](docs/FEATURES.md), [ADR](docs/adr/README.md) і [математичний покажчик](math/README.md) визначають відповідальність модулів, формати та числові свідчення.

## Дослідіть рушій

- [CRATE production suite](docs/CRATE_PRODUCTION_SUITE.md) — обмежений виробничий процес.
- [Hip-hop preset crate](examples/hip-hop-presets/README.md) — детерміновані стартові пресети.
- [MIDI та ресемплінг](docs/MIDI_AND_RESAMPLING.md) — таймінг і зміна висоти тону.
- [Плагіни](docs/PLUGINS.md) — межі офлайн DSP-розширень.
- [Quantum Audio Engine](docs/QUANTUM_AUDIO_ENGINE.md) — дослідницький та інженерний статус.

Перед зміною рушія, DSP-графа або форматів паків прочитайте [CONTRIBUTING.md](CONTRIBUTING.md). VentuSample поширюється за [Apache-2.0](LICENSE).

**Детерміновані входи. Обмежена обробка. Явні формати. Офлайн-рендеринг.**
