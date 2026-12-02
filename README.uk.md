
<p align="center"><picture><source media="(prefers-color-scheme: dark)" srcset="assets/readme/hero-banner-dark.svg"><source media="(prefers-color-scheme: light)" srcset="assets/readme/hero-banner-light.svg"><img src="assets/readme/hero-banner-light.svg" alt="Процедурна робоча станція семплів VentuSample" width="880"></picture></p>
<h1 align="center">VentuSample — процедурна робоча станція семплів</h1>
<p align="center"><strong>Офлайн-середовище C++20 для детермінованої генерації семплів, перевіреного імпорту WAV, творчої DSP-обробки та експорту PCM16.</strong></p>
<p align="center"><a href="https://github.com/Ivan-VHS/VentuSample/actions/workflows/ci.yml"><img alt="CI" src="https://img.shields.io/github/actions/workflow/status/Ivan-VHS/VentuSample/ci.yml?branch=main&style=flat-square&label=CI"></a> <a href="LICENSE"><img alt="Apache-2.0" src="https://img.shields.io/github/license/Ivan-VHS/VentuSample?style=flat-square"></a></p>

[Швидкий старт](#швидкий-старт) · [Revival](#оновлення-документації-revival) · [Візуальний огляд](#візуальний-огляд) · [Архітектура](#архітектура) · [Документація](docs/README.md)

> **Межа продукту:** VentuSample генерує та обробляє аудіо офлайн. Це не real-time audio engine, DAW, VST/AU host чи хмарний сервіс. Необов’язкова desktop-оболонка Qt 6 відокремлена від переносимого DSP/core build. Виявлення plugin manifest саме по собі не завантажує код.

## Пов’язаний продукт ОС: DuckOS

[English](README.md) · [Українська](README.uk.md) · [Русский](README.ru.md) · [简体中文](README.zh-CN.md)

<p align="center"><img src="assets/readme/dashboard.svg" alt="Огляд проєкту VentuSample" width="100%"></p>

[Вихідний код](https://github.com/Ivan-VHS/VentuSample) · [CI workflow](.github/workflows/ci.yml) · [Індекс документації](docs/README.md) · [Apache-2.0](LICENSE)

## Реальний знімок desktop-застосунку

<p align="center"><a href="assets/screenshots/ventusample-studio.png"><img src="assets/screenshots/ventusample-studio.png" alt="Реальний знімок VentuSample у Windows" width="100%"></a></p>
<p align="center"><sub>1920×1080 · Натисніть зображення, щоб відкрити оригінальний PNG.</sub></p>

Справжній скріншот VentuSample, запущеного на Windows CI desktop. Зображення захоплене зібраним Qt-застосунком; банер і схема потоку даних — окремі авторські SVG-ілюстрації.

### Архітектура одним поглядом

<p align="center"><img src="assets/readme/workflow.svg" alt="VentuSample implemented data flow" width="100%"></p>

Реальний шлях: параметри й seed → C++20 renderer → stereo buffer → необов’язковий офлайн-DSP → PCM16 WAV і JSON manifest.


[![C++20 CI](https://img.shields.io/github/actions/workflow/status/Ivan-VHS/VentuSample/ci.yml?branch=main&label=C%2B%2B20%20CI)](https://github.com/Ivan-VHS/VentuSample/actions/workflows/ci.yml)  [![Qt desktop jobs](https://img.shields.io/github/actions/workflow/status/Ivan-VHS/VentuSample/ci.yml?branch=main&label=Qt%20desktop%20jobs)](https://github.com/Ivan-VHS/VentuSample/actions/workflows/ci.yml)  [![License](https://img.shields.io/github/license/Ivan-VHS/VentuSample)](LICENSE)


> **Призначення:** VentuSample — нативна робоча станція на C++20 для детермінованої процедурної генерації семпл-паків і офлайн-обробки WAV. За наявності Qt доступний desktop-інтерфейс Qt 6; ядро DSP можна збирати окремо. Це не hosted web demo, browser sandbox, DAW, host аудіопристроїв або production audio service. Документацію звірено з `main` **22.11.2026**.

## Призначення та межі

VentuSample створює локальні hip-hop sample packs на основі явних параметрів і seed. Застосунок рендерить аудіо, обробляє підтримувані WAV через офлайн-DSP та записує версійовані JSON-manifest із налаштуваннями й даними про результат. DAW, аудіоінтерфейс, мережа чи hosted backend не потрібні.

Цільова аудиторія — beatmakers, sound designers, розробники аудіо, QA-інженери та рев’юери, яким потрібна детермінована й перевірювана генерація семплів та повторювана офлайн-обробка.

### Реалізовані можливості

| Напрям | Реалізована поведінка | Межа |
|---|---|---|
| Процедурний генератор | Full Loop, Melody, Drums, Bass та One-Shot Kit | локальний рендеринг; однакові seed і налаштування відтворюють той самий результат |
| Експорт аудіо | stereo PCM16 WAV і версійований JSON-manifest | локальні файли; наявні файли не перезаписуються |
| Імпорт WAV | підтримувані вихідні PCM16 mono/stereo файли | перевіряються розмір, кількість кадрів, sample rate і формат |
| Quantum Audio Engine | 133 типізовані ідентифікатори модулів та 21 повторно використовуване DSP-ядро | творча офлайн-DSP, не фізичні квантові обчислення |
| Migrated C11 processing | обмежений WAV I/O, фільтри, компресор, насичення, limiter і вимірювання | окрема C11-ціль, офлайн-буфери |
| Offline spectrum analysis | FFT-пік, спектральний центроїд і 85% rolloff наявного буфера | обмежений FFT 256–65 536 точок; без доступу до пристроїв |
| Ресемплінг | обмежена лінійна інтерполяція для mono/stereo буферів | якість для попереднього перегляду; без anti-alias фільтрації |
| MIDI inspection | розбір Standard MIDI File формату 0/1, нот, темпу та розміру такту | обмежений read-only parser; без MIDI-пристроїв і відтворення |
| Stochastic Router | необов’язкова seeded-маршрутизація через вісім вбудованих процесорів | офлайн-обробка буфера; вимкнено за замовчуванням |
| Plugin Manager | 19 вбудованих інструментів і перевірений C++20 handler API | виявлення manifest — лише метадані; без довільного DLL/SO loading |
| Atomic-Quantum 133 | окрема обмежена класична симуляція | без доступу до квантового обладнання |
| Reaper bridge | необов’язковий C17 integer-expression ABI під час збірки | явний локальний шлях до source; не є частиною audio DSP |

14 профілів генератора: Boom Bap, Billionaire Golden Era, East Coast, Harlem Dip-Trap, G-Unit, Modern Trap, Atlanta Trap, UK Drill, UK Grime, Memphis, Jazz Rap, G-Funk, Boom Trap і Cripple Trill.

Застосунок не є real-time аудіорушієм. Рендеринг і DSP виконуються офлайн у worker threads; немає callback аудіопристрою, playback hot-swap, VST/AU host, довільного завантажувача сторонніх плагінів чи DAW automation.

Скріншот Windows нижче — знімок desktop-застосунку, а не браузерне прев’ю.


## Інтеграція з Reaper

## Політика виконання плагінів

Нативний plugin host перевіряє параметри генерації та застосовує ліміт розміру пакета, кореляцію запуску й метрики стану. Див. [політику виконання плагінів](docs/PLUGIN_EXECUTION_POLICY.md). Soft deadline фіксується після повернення обробника й не є примусовим скасуванням.

VentuSample може використовувати версійований C17 ABI Reaper для детермінованих керувальних виразів і пошуку selfhood. Reaper не працює в real-time DSP: генерація, буфери, маршрутизація та offline-обробка залишаються в нативному C++20.

Докладніше: [інтеграція Reaper](docs/REAPER_RUNTIME_INTEGRATION.md).

## Швидкий старт

**Вимоги:** CMake 3.21+, компілятор C++20 (GCC, Clang або MSVC) і Git. Для desktop-застосунку потрібен Qt 6 Widgets; core можна зібрати без Qt. Ninja необов’язковий.

Linux desktop build (пакети Ubuntu 24.04, що використовуються CI):

~~~sh
sudo apt-get update
sudo apt-get install -y cmake ninja-build g++ qt6-base-dev
git clone https://github.com/Ivan-VHS/VentuSample.git
cd VentuSample
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DVENTU_BUILD_DESKTOP=ON -DVENTU_BUILD_TESTS=ON
cmake --build build --parallel 2
ctest --test-dir build --output-on-failure
./build/VentuSample
~~~

Переносиме ядро без Qt:

~~~sh
cmake -S . -B build-core -DCMAKE_BUILD_TYPE=Release -DVENTU_BUILD_DESKTOP=OFF -DVENTU_BUILD_TESTS=ON
cmake --build build-core --parallel
ctest --test-dir build-core --output-on-failure
~~~

Windows: MSVC і Qt 6:

~~~sh
cmake -S . -B build -A x64 -DCMAKE_BUILD_TYPE=Release -DVENTU_BUILD_DESKTOP=ON -DVENTU_BUILD_TESTS=ON
cmake --build build --config Release --parallel 2
ctest --test-dir build -C Release --output-on-failure
~~~

## Оновлення документації Revival

| Було | Стало |
|---|---|
| Один статичний hero | Парні SVG для світлої й темної тем з fallback |
| Генератор, DSP та UI описані разом | Чіткий офлайн-конвеєр і межі продукту |
| Знімок і схема не завжди розрізнялися | Реальний знімок Studio та окремо позначена схема потоку |
| Варіанти збирання розкидані | Linux desktop, Windows desktop і core без Qt описані окремо |
| Статуси функцій розподілені між сторінками | Зведення з посиланнями на DSP, plugin та architecture contracts |

Це оновлення документації, **не нова версія ПЗ й не оголошення релізу**. Поведінку визначають код, тести, manifest і схеми.

## Реалізований функціонал

| Напрям | Поточна поведінка | Межа |
|---|---|---|
| Процедурний генератор | Loop, Melody, Drums, Bass і One-Shot Kit; 14 профілів | Повторюваність за однакових seed і налаштувань |
| Audio I/O | PCM16 WAV import/export і версіонований JSON manifest | Перевірені локальні файли, без cloud sync |
| Offline DSP | Фільтри, saturation, linked stereo compression, limiting і вимірювання | Офлайн-буфери, без audio-device callback |
| Quantum Audio Engine | Каталог типізованих модулів і повторно використовувані kernels | Творчий DSP-каталог, не фізичні quantum обчислення |
| Stochastic Router | Необов’язкова seeded-маршрутизація вбудованих processors | Офлайн-обробка, вимкнена за замовчуванням |
| Plugin Manager | Вбудовані інструменти та reviewed C++ handler API | Metadata discovery не завантажує довільні DLL/SO |
| MIDI / analysis | Обмежений MIDI-інспектор і offline FFT | Без MIDI-пристрою та playback |
| Reaper bridge | Необов’язковий C17 integer-expression ABI | Явний локальний source path; не DSP engine |

## Візуальний огляд

<table><tr><td width="50%"><a href="assets/screenshots/ventusample-studio.png"><img src="assets/screenshots/ventusample-studio.png" alt="Знімок desktop-застосунку VentuSample" width="100%"></a><p><sub><strong>Реальний знімок</strong> — запущений застосунок, не mock-up.</sub></p></td><td width="50%"><img src="assets/readme/workflow.svg" alt="Потік VentuSample: параметри, генератор, аудіобуфер, offline DSP та WAV export" width="100%"><p><sub><strong>Архітектурна ілюстрація</strong> — data path, а не скриншот UI.</sub></p></td></tr></table>

## Архітектура

~~~mermaid
flowchart LR
  A[Параметри + seed] --> B[C++20 generator]
  B --> C[Stereo float buffer]
  C --> D[Необов’язковий offline DSP / routing]
  D --> E[PCM16 WAV]
  D --> F[Versioned JSON manifest]
  G[Qt 6 desktop shell] --> A
  H[Перевірений WAV input] --> D
  I[Native tests] --> B
~~~

## Конфігурація та довіра

Кореневі .env, обліковий запис, API token і мережа не потрібні. Реальні опції CMake:

| Опція | Типове значення | Призначення |
|---|---:|---|
| VENTU_BUILD_DESKTOP | ON | Збирання desktop target із Qt 6 Widgets, коли Qt доступний |
| VENTU_BUILD_TESTS | ON | Збирання нативних тестів |
| VENTU_ENABLE_SANITIZERS | OFF | ASan/UBSan для підтримуваних GCC/Clang |
| REAPER_SOURCE_DIR | порожньо | Явний локальний checkout Reaper для необов’язкового expression bridge |

Plugin manifest виявляється як metadata. Плагін залишається неактивним, доки не підключено явно перевірений native C++ handler; довільні entrypoints і DLL/SO не завантажуються.

## Структура репозиторію

| Шлях | Призначення |
|---|---|
| src/ | C++20 generator, renderer, DSP kernels, plugin manager, Qt UI та bridge |
| src/compat/pytyliki-dsp/ | Перенесена бібліотека обробки C11 |
| integrations/cockos-reaper/ | Необов’язкові Lua actions для REAPER |
| tests/ | Native DSP, generator, manifest, UI і regression-тести |
| schemas/ | Версіоновані preset, plugin і report contracts |
| docs/ | Audio pipeline, plugins, presets, architecture та UI |
| assets/readme/ | Адаптивний hero і workflow-ілюстрація |
| assets/screenshots/ | Знімки desktop UI |
| .github/workflows/ | Native CI та quality checks |

## Перевірки та поточний статус

~~~sh
cmake --build build --config Release --parallel
ctest --test-dir build -C Release --output-on-failure
git diff --check
~~~

Див. [архітектуру](docs/ARCHITECTURE.md), [матрицю функцій](docs/FEATURES.md), [Plugin Manager](docs/PLUGINS.md), [MIDI і resampling](docs/MIDI_AND_RESAMPLING.md), [Quantum Audio Engine](docs/QUANTUM_AUDIO_ENGINE.md). CI screenshots є workflow artifacts; passing tests не означають web deployment чи tagged Windows release.

## Розробка

Читайте [CONTRIBUTING.md](CONTRIBUTING.md), [README Visual Standard](docs/README_VISUAL_STANDARD.md) і [SECURITY.md](SECURITY.md). Зміни DSP, file bounds, manifest або plugin lifecycle потребують цільових native tests.

## Ліцензія

[Apache-2.0](LICENSE).
