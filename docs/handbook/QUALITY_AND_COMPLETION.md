# Качество и доказуемая готовность — VentuSample

## Проверяемость аудио-результата
Каждый render evidence должен фиксировать seed, engine SHA/version, profile ID/version, параметры, sample rate, bit depth/sample format, channel layout, длительность, export format, host environment и checksum артефакта.

## Уровни проверки
1. Параметры валидны и ограничены.
2. Session manifest проходит schema validation.
3. Генератор воспроизводит зафиксированный сценарий в одинаковой среде.
4. DSP regression и boundary tests проходят.
5. Render artifact читается, имеет ожидаемую длительность/канальность и не повреждён.
6. Release ZIP и checksum проверены на чистой среде.

## Оценка 0–100
Пять областей по 20 баллов: архитектура/контракты; генерация и DSP; аудио- и schema tests; documentation/workstation UX; release и provenance. 20 баллов требуют тестовых результатов на конкретном SHA, а не одной демонстрационной записи.

## Gate для 100%
100% возможно для чётко названного профиля и целевых платформ, если все его сценарии, форматы, ограничения, тесты, экспорт и выпуск подтверждены. Не объявляй cross-platform bit-identical render без соответствующих parity tests. Непроверенная платформа остаётся неподтверждённой.