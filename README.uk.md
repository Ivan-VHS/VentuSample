<!-- VentuSample README · Українська · top-tier repository identity v1 -->
<!-- VentuSample / editorial README identity 2027 -->
<div align="center">
<img src="docs/brand/readme-cover-2027.svg" alt="VentuSample editorial identity cover" width="100%" />
<h1>VentuSample — генератор хіп-хоп бітів і паків семплів</h1>
<p><strong>Створюйте завершені біти. Формуйте цілісні паки семплів. Зберігайте відтворюваність кожного рендера.</strong></p>
<p><a href="README.md">English</a> · <a href="README.uk.md">Українська</a> · <a href="README.ru.md">Русский</a> · <a href="README.zh-CN.md">简体中文</a></p>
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

## Візуальна айдентика та докази

Обкладинка є редакційним елементом айдентики, а не скриншотом застосунку. Візуалізації хвиль або процесів подаються лише як концептуальні чи технічні ілюстрації. Справжні знімки продукту мають бути зроблені з робочої desktop-збірки й містити точний коміт, профіль збірки, аудіобекенд та умови захоплення; згенеровані зображення не називаються рендером біта чи живим екраном DAW.

---

> 声有其源，节奏有其序。
