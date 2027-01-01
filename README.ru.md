<!-- VentuSample README · ru · project maintainer: Ivan-VHS -->
<div align="center">
<img src="assets/screenshots/ventusample-studio.png" alt="Скриншот нативной студии VentuSample" width="100%" />
<img src="design-system/ventusample-wavefield.svg" alt="Графика звукового и ритмического поля VentuSample" width="48%" />

# VentuSample — генератор хип-хоп-битов и наборов сэмплов

**Создавайте готовые биты и цельные наборы сэмплов с воспроизводимым рендерингом.**

[English](README.md) · [Українська](README.uk.md) · [Русский](README.ru.md) · [简体中文](README.zh-CN.md)

<img src="https://img.shields.io/badge/Engine-C%2B%2B20%20%7C%20C11-171717?style=for-the-badge" alt="C++20 and C11" />
<img src="https://img.shields.io/badge/Build-CMake-f0c94a?style=for-the-badge" alt="CMake" />
<img src="https://img.shields.io/badge/Workflow-Local%20%26%20reproducible-171717?style=for-the-badge" alt="Local reproducible workflow" />
<img src="https://img.shields.io/badge/README-4_languages-f0c94a?style=for-the-badge" alt="Four languages" />
</div>

## О проекте

VentuSample — локальная настольная музыкальная среда с двумя основными результатами: полноценными хип-хоп-битами и организованными наборами сэмплов. Повторяемая генерация опирается на музыкальный профиль, BPM, тональность, грув, характер звучания и явное зерно. Исходное аудио остаётся локальным, не перезаписывается и не загружается без разрешения.

## Основной творческий процесс

`Выбрать направление → задать профиль, BPM, тональность и грув → создать варианты → прослушать и доработать → экспортировать аудио, MIDI (если применимо) и манифест.`

## Творческие возможности

- Beat Generator создаёт цельные лупы по стилевому профилю, темпу, тональности, груву, характеру звучания и зерну генерации.
- Sample Pack Builder формирует упорядоченные one-shot-наборы и исходный материал с едиными именами и метаданными.
- Прослушивайте и сравнивайте детерминированные варианты до печати выбранного результата.
- Экспортируйте WAV, MIDI (когда применимо) и версионированный манифест набора с параметрами генерации.
- Аранжировка, нарезка, саунд-дизайн, DSP, анализ, мастеринг и воспроизведение поддерживают основной процесс «бит + набор».
- Общее нативное ядро обслуживает настольную рабочую станцию и документированные интерфейсы игрового аудио.

## Технологии

| Area | Details |
|---|---|
| Нативный движок | C++20 / C11 |
| Графическая среда | Нативный Qt 6 при наличии |
| Сборка и тесты | CMake + CTest |
| Рендеринг | Локальный, управляемый зерном и параметрами |
| Результаты | WAV, MIDI при поддержке, версионированные манифесты |

## Сборка и тесты

Соберите нативный движок и запустите набор тестов.

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DVENTU_BUILD_TESTS=ON
cmake --build build --parallel
ctest --test-dir build --output-on-failure
```

The Qt desktop target is enabled when a compatible Qt 6 installation is available. The native core does not require optional .NET components.

## Границы продукта

Генерация выполняется локально и определяется параметрами. Нативное ядро собирается без дополнительных компонентов .NET; настольная цель Qt включается только при наличии совместимой установки Qt 6. Основной аудиорезультат — WAV; экспорт MIDI зависит от конкретного процесса.

## Документация

- [Ventu DAW Studio](docs/VENTU_DAW_STUDIO_V1.md)
- [Система продукта](PRODUCT_SYSTEM.md)
- [Матрица возможностей](docs/FEATURES.md)
- [Направление «биты и сэмпл-паки»](docs/PRODUCT_DIRECTION_PACKS_BEATS_V1.md)
- [Контракт игрового аудио-рантайма](docs/GAME_AUDIO_RUNTIME_V1.md)
- [Contributing](CONTRIBUTING.md)
- [Лицензия](LICENSE)

## Ведущий проекта

[ Ivan-VHS ](https://github.com/Ivan-VHS)
