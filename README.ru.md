<!-- VentuSample README · Русский · top-tier repository identity v1 -->
<!-- VentuSample / editorial README identity 2027 -->
<div align="center">
<img src="docs/brand/readme-cover-2027.svg" alt="VentuSample editorial identity cover" width="100%" />
<h1>VentuSample — генератор хип-хоп-битов и наборов сэмплов</h1>
<p><strong>Создавайте полноценные биты. Формируйте цельные наборы сэмплов. Сохраняйте воспроизводимость каждого рендера.</strong></p>
<p><a href="README.md">English</a> · <a href="README.uk.md">Українська</a> · <a href="README.ru.md">Русский</a> · <a href="README.zh-CN.md">简体中文</a></p>
</div>

## Обзор

VentuSample — настольный инструмент локального производства с двумя основными результатами: готовыми хип-хоп-битами и организованными наборами сэмплов. Повторяемую генерацию определяют музыкальный профиль, BPM, тональность, грув, характер звучания и явный seed. Исходное аудио остаётся локальным и не перезаписывается и не загружается без явного действия пользователя.

## Возможности производства

- Генерация полных битовых циклов по профилю стиля, темпу, тональности, груву, характеру звучания и seed.
- Создание упорядоченных one-shot-сэмплов и повторно используемого материала с едиными именами и метаданными.
- Прослушивание и сравнение детерминированных вариаций до печати выбранного варианта.
- Экспорт WAV, MIDI при поддержке и версионированного манифеста набора с параметрами генерации.
- Аранжировка, нарезка, саунд-дизайн, DSP, анализ, мастеринг и воспроизведение в рамках процесса создания битов и наборов.
- Общее нативное ядро для настольной рабочей станции и документированных интерфейсов игрового аудио.

## Творческий процесс

```text
Выберите творческое направление → задайте профиль, BPM, тональность и грув → создайте варианты → прослушайте и уточните → экспортируйте аудио, поддерживаемый MIDI и манифест.
```

## Быстрый старт

Для сборки движка нужны CMake и нативный инструментарий с поддержкой C++20/C11. Настольная цель Qt 6 включается при наличии совместимой установки Qt 6. Нативное ядро не требует необязательных компонентов .NET.

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DVENTU_BUILD_TESTS=ON\ncmake --build build --parallel\nctest --test-dir build --output-on-failure
```

## Требования

The Qt desktop target is enabled only when a compatible Qt 6 installation is available. Optional .NET components are not required by the native core.

## Границы продукта

Генерация выполняется локально и управляется параметрами. WAV — основной аудиоформат результата; экспорт MIDI зависит от выбранного процесса. Настольная цель Qt 6 необязательна и требует совместимой установки Qt 6. Нативное ядро собирается без необязательных компонентов .NET.

## Распределение ответственности

Reaper отвечает за творческую логику, детерминированную оркестрацию и рабочие процессы приложения. Нативный движок выполняет DSP и обработку аудио с жёсткими временными ограничениями. Аудиофункциональность сосредоточена в VentuSample.

## Документация

- [Ventu DAW Studio](docs/VENTU_DAW_STUDIO_V1.md)
- [Product system](docs/PRODUCT_SYSTEM.md)
- [Feature matrix](docs/FEATURES.md)
- [Beat and sample-pack direction](docs/PRODUCT_DIRECTION_PACKS_BEATS_V1.md)
- [Game-audio runtime contract](docs/GAME_AUDIO_RUNTIME_V1.md)
- [Contributing](docs/CONTRIBUTING.md)
- [License](LICENSE)

## Сборка и тесты

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DVENTU_BUILD_TESTS=ON
cmake --build build --parallel
ctest --test-dir build --output-on-failure
```

## Участие и лицензия

Contributions should follow [CONTRIBUTING.md](docs/CONTRIBUTING.md). Licensing terms are in [LICENSE](LICENSE).

---

<sub>Maintained by [Ivan-VHS](https://github.com/Ivan-VHS). Beat and sample generation remains local, parameterized and auditable.</sub>

## Визуальная айдентика и доказательства

Обложка — редакционный элемент айдентики, а не скриншот приложения. Визуализации волн и процессов представлены только как концептуальные или технические иллюстрации. Настоящие снимки продукта должны быть сделаны из работающей desktop-сборки и сопровождаться точным коммитом, профилем сборки, аудиобэкендом и условиями захвата; сгенерированные изображения не называются рендером бита или экраном запущенной DAW.

---

> 声有其源，节奏有其序。
