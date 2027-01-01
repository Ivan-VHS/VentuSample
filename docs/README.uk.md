<!-- VentuSample README · uk · project maintainer: Ivan-VHS -->
<div align="center">
<img src="assets/screenshots/ventusample-studio.png" alt="Знімок нативної студії VentuSample" width="100%" />
<img src="design-system/ventusample-wavefield.svg" alt="Графіка звукового й ритмічного поля VentuSample" width="48%" />

# VentuSample — генератор хіп-хоп-бітів і наборів семплів

**Створюйте готові біти й цілісні набори семплів із відтворюваним рендерингом.**

[English](README.md) · [Українська](README.uk.md) · [Русский](README.ru.md) · [简体中文](README.zh-CN.md)

<img src="https://img.shields.io/badge/Engine-C%2B%2B20%20%7C%20C11-171717?style=for-the-badge" alt="C++20 and C11" />
<img src="https://img.shields.io/badge/Build-CMake-f0c94a?style=for-the-badge" alt="CMake" />
<img src="https://img.shields.io/badge/Workflow-Local%20%26%20reproducible-171717?style=for-the-badge" alt="Local reproducible workflow" />
<img src="https://img.shields.io/badge/README-4_languages-f0c94a?style=for-the-badge" alt="Four languages" />
</div>

## Про проєкт

VentuSample — локальне настільне музичне середовище з двома основними результатами: повноцінними хіп-хоп-бітами та впорядкованими наборами семплів. Відтворювана генерація спирається на музичний профіль, BPM, тональність, грув, характер звучання й явне зерно. Вихідне аудіо залишається локальним, не перезаписується та не завантажується без дозволу.

## Основний творчий процес

`Обрати напрям → задати профіль, BPM, тональність і грув → створити варіанти → прослухати й доопрацювати → експортувати аудіо, MIDI (за потреби) та маніфест.`

## Творчі можливості

- Beat Generator створює цілісні лупи за стильовим профілем, темпом, тональністю, грувом, характером звучання та зерном генерації.
- Sample Pack Builder формує впорядковані one-shot-набори й вихідний матеріал з узгодженими назвами та метаданими.
- Прослуховуйте й порівнюйте детерміновані варіанти перед друком вибраного результату.
- Експортуйте WAV, MIDI (коли застосовно) та версійований маніфест набору з параметрами генерації.
- Аранжування, нарізання, саунд-дизайн, DSP, аналіз, мастеринг і відтворення підтримують основний процес «біт + набір».
- Спільне нативне ядро обслуговує настільну робочу станцію та задокументовані інтерфейси ігрового аудіо.

## Технології

| Area | Details |
|---|---|
| Нативний рушій | C++20 / C11 |
| Графічне середовище | Нативний Qt 6 за наявності |
| Збирання й тести | CMake + CTest |
| Рендеринг | Локальний, керований зерном і параметрами |
| Результати | WAV, MIDI за підтримки, версійовані маніфести |

## Збирання та тести

Зберіть нативний рушій і запустіть набір тестів.

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DVENTU_BUILD_TESTS=ON
cmake --build build --parallel
ctest --test-dir build --output-on-failure
```

The Qt desktop target is enabled when a compatible Qt 6 installation is available. The native core does not require optional .NET components.

## Межі продукту

Генерація виконується локально й визначається параметрами. Нативне ядро збирається без додаткових компонентів .NET; настільна ціль Qt вмикається лише за наявності сумісної інсталяції Qt 6. Основний аудіорезультат — WAV; експорт MIDI залежить від конкретного процесу.

## Документація

- [Ventu DAW Studio](docs/VENTU_DAW_STUDIO_V1.md)
- [Система продукту](PRODUCT_SYSTEM.md)
- [Матриця можливостей](docs/FEATURES.md)
- [Напрям «біти та семпл-паки»](docs/PRODUCT_DIRECTION_PACKS_BEATS_V1.md)
- [Контракт ігрового аудіо-рантайму](docs/GAME_AUDIO_RUNTIME_V1.md)
- [Contributing](CONTRIBUTING.md)
- [Ліцензія](LICENSE)

## Керівник проєкту

[ Ivan-VHS ](https://github.com/Ivan-VHS)
