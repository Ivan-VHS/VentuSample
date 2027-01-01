<!-- VentuSample README · Українська · top-tier repository identity v1 -->
<div align="center">
<img src="config/assets/screenshots/ventusample-studio.png" alt="VentuSample native desktop studio screenshot" width="100%" />
<img src="docs/design-system/ventusample-wavefield.svg" alt="VentuSample sound and beat wavefield artwork" width="70%" />

# VentuSample — генератор хіп-хоп бітів і паків семплів

**Створюйте завершені біти. Формуйте цілісні паки семплів. Зберігайте відтворюваність кожного рендера.**

[English](README.md) · [Українська](README.uk.md) · [Русский](README.ru.md) · [简体中文](README.zh-CN.md)

<img src="https://img.shields.io/badge/Engine-C%2B%2B20%20%7C%20C11-171717?style=for-the-badge" alt="C++20 and C11 engine" />
<img src="https://img.shields.io/badge/Build-CMake-d4af37?style=for-the-badge" alt="CMake build" />
<img src="https://img.shields.io/badge/Workflow-Local%20%7C%20Seeded-171717?style=for-the-badge" alt="Local seeded workflow" />
</div>

## Огляд

VentuSample — настільний інструмент локального виробництва з двома основними результатами: повноцінними хіп-хоп бітами та впорядкованими паками семплів. Повторювану генерацію визначають музичний профіль, BPM, тональність, грув, характер звучання та явний seed. Вихідне аудіо залишається локальним і не перезаписується та не завантажується непомітно для користувача.

## Можливості виробництва

- Генерація повних бітових циклів за профілем стилю, темпом, тональністю, грувом, характером звучання та seed.
- Створення впорядкованих one-shot семплів і повторно використовуваного матеріалу зі сталими назвами та метаданими.
- Прослуховування й порівняння детермінованих варіацій до друку вибраного варіанта.
- Експорт WAV, MIDI за підтримки та версійованого маніфесту пакета з параметрами генерації.
- Аранжування, нарізання, саунд-дизайн, DSP, аналіз, мастеринг і відтворення в межах процесу створення бітів і паків.
- Спільне нативне ядро для настільної робочої станції та документованих інтерфейсів ігрового аудіо.

## Творчий процес

```text
Оберіть творчий напрям → задайте профіль, BPM, тональність і грув → згенеруйте варіації → прослухайте й уточніть → експортуйте аудіо, підтримуваний MIDI та маніфест.
```

## Швидкий старт

Для збирання рушія потрібні CMake і нативний інструментарій із підтримкою C++20/C11. Настільна ціль Qt 6 вмикається за наявності сумісної інсталяції Qt 6. Нативне ядро не потребує необов’язкових компонентів .NET.

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DVENTU_BUILD_TESTS=ON\ncmake --build build --parallel\nctest --test-dir build --output-on-failure
```

## Вимоги

The Qt desktop target is enabled only when a compatible Qt 6 installation is available. Optional .NET components are not required by the native core.

## Межі продукту

Генерація відбувається локально й керується параметрами. WAV — основний аудіоформат результату; експорт MIDI залежить від вибраного робочого процесу. Настільна ціль Qt 6 необов’язкова й потребує сумісної інсталяції Qt 6. Нативне ядро збирається без необов’язкових компонентів .NET.

## Розподіл відповідальності

Reaper відповідає за творчу логіку, детерміновану оркестрацію та робочі процеси застосунку. Нативний рушій виконує DSP і обробку аудіо з жорсткими часовими обмеженнями. Аудіофункціональність зосереджена у VentuSample.

## Документація

- [Ventu DAW Studio](docs/VENTU_DAW_STUDIO_V1.md)
- [Product system](docs/PRODUCT_SYSTEM.md)
- [Feature matrix](docs/FEATURES.md)
- [Beat and sample-pack direction](docs/PRODUCT_DIRECTION_PACKS_BEATS_V1.md)
- [Game-audio runtime contract](docs/GAME_AUDIO_RUNTIME_V1.md)
- [Contributing](docs/CONTRIBUTING.md)
- [License](LICENSE)

## Збирання та тести

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DVENTU_BUILD_TESTS=ON
cmake --build build --parallel
ctest --test-dir build --output-on-failure
```

## Участь і ліцензія

Contributions should follow [CONTRIBUTING.md](docs/CONTRIBUTING.md). Licensing terms are in [LICENSE](LICENSE).

---

<sub>Maintained by [Ivan-VHS](https://github.com/Ivan-VHS). Beat and sample generation remains local, parameterized and auditable.</sub>
