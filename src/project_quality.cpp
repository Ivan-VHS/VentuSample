#include "project_quality.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <set>
#include <string_view>

namespace ventu {
namespace {

constexpr const char* specializationAliases[] = {
    "Профилизация", "Профильная направленность", "Профессиональная специализация",
    "Предметная специализация", "Отраслевая специализация", "Профессиональное профилирование",
    "Узкопрофильная ориентация", "Экспертная направленность", "Функциональная специализация",
    "Тематическая специализация", "Профильная дифференциация", "Предметная концентрация",
    "Профессиональная профилизация", "Специализированная направленность",
    "Компетентностная специализация", "Отраслевое профилирование", "Целевая специализация",
    "Углублённая профильная подготовка", "Экспертная специализация", "Системная профилизация"
};
constexpr const char* tactfulnessAliases[] = {
    "Деликатность", "Дипломатичность", "Корректность", "Учтивость", "Вежливость",
    "Обходительность", "Предупредительность", "Сдержанность", "Чуткость", "Уважительность",
    "Этичность", "Тактичное поведение", "Корректность взаимодействия", "Деликатность общения",
    "Чувство меры", "Коммуникативная гибкость", "Доброжелательность", "Ненавязчивость",
    "Внимательность к собеседнику", "Культура взаимодействия"
};
constexpr const char* formulaAliases[] = {
    "Математическая строгость формул и расчётов", "Вычислительная точность",
    "Формальная корректность математических выражений", "Расчётная обоснованность",
    "Алгоритмическая определённость", "Математическая выверенность",
    "Точность вычислительных операций", "Строгость математического аппарата",
    "Корректность расчётных зависимостей", "Формальная непротиворечивость",
    "Вычислительная надёжность", "Однозначность математической формализации",
    "Аналитическая точность", "Размерная согласованность формул", "Воспроизводимость расчётов",
    "Корректность вычислительных процедур", "Точность математического моделирования",
    "Методологическая строгость вычислений", "Проверяемость математических выражений",
    "Согласованность формул и расчётных моделей"
};
constexpr const char* namingAliases[] = {
    "Разработка названий", "Создание названий", "Формирование брендов", "Бренд-нейминг",
    "Создание брендовых имён", "Разработка фирменных наименований", "Проектирование названий",
    "Генерация названий", "Брендовая номинация", "Коммерческая номинация",
    "Разработка товарных знаков", "Формирование бренд-идентичности",
    "Создание вербальной идентичности", "Лингвистическое проектирование бренда",
    "Марочная номинация", "Разработка корпоративных имён", "Концептуализация названия",
    "Формирование имиджевого имени", "Создание рыночного наименования", "Стратегический нейминг"
};
constexpr const char* marketingAliases[] = {
    "Продвижение", "Рыночное позиционирование", "Коммерческое продвижение", "Бренд-менеджмент",
    "Рыночная коммуникация", "Рекламная деятельность", "Марочная стратегия", "Коммерческая стратегия",
    "Рыночное развитие", "Продвижение продукции", "Управление спросом", "Продвижение бренда",
    "Маркетинговое управление", "Рыночная аналитика", "Стратегическое продвижение",
    "Коммуникационный менеджмент", "Клиентское взаимодействие", "Формирование спроса",
    "Рыночная дифференциация", "Комплекс маркетинговых мероприятий"
};
constexpr const char* recognitionAliases[] = {
    "Известность", "Распознаваемость", "Идентифицируемость", "Узнаваемость бренда",
    "Брендовая заметность", "Рыночная известность", "Потребительская узнаваемость",
    "Визуальная идентифицируемость", "Марочная узнаваемость", "Информационная заметность",
    "Репутационная известность", "Устойчивое распознавание", "Брендовая идентификация",
    "Потребительское распознавание", "Медийная заметность", "Общественная известность",
    "Ассоциативная узнаваемость", "Визуальная запоминаемость", "Сила брендового присутствия",
    "Уровень распознавания бренда"
};

constexpr std::array<QualityConcept, 6> concepts{{
    {"specialization", "Специализация", "Профиль, подтверждённая область работы и явные исключения.",
     specializationAliases, std::size(specializationAliases)},
    {"tactfulness", "Тактичность", "Аудитория, уважительный тон, срочность, согласие и явная неопределённость.",
     tactfulnessAliases, std::size(tactfulnessAliases)},
    {"formula_technicality", "Техничность формул и расчётов",
     "Единицы, точность, округление, конечные значения, допуски и воспроизводимость.",
     formulaAliases, std::size(formulaAliases)},
    {"naming", "Нейминг", "Каноническое имя продукта и стабильный машиночитаемый идентификатор.",
     namingAliases, std::size(namingAliases)},
    {"marketing", "Маркетинг", "Публичные утверждения, связанные с проверяемыми свидетельствами.",
     marketingAliases, std::size(marketingAliases)},
    {"recognition", "Узнаваемость", "Измеряемый показатель с источником, периодом и объёмом выборки.",
     recognitionAliases, std::size(recognitionAliases)}
}};

bool text(const std::string& value, std::size_t limit) {
    return !value.empty() && value.size() <= limit &&
        value.find('\0') == std::string::npos;
}

bool formulaValid(const FormulaContract& formula) {
    return text(formula.id, 96u) && text(formula.unit, 64u) &&
        std::isfinite(formula.absoluteTolerance) && formula.absoluteTolerance >= 0.0 &&
        std::isfinite(formula.relativeTolerance) && formula.relativeTolerance >= 0.0 &&
        formula.deterministic;
}

} // namespace

std::size_t qualityConceptCount() noexcept { return concepts.size(); }

const QualityConcept& qualityConceptAt(std::size_t index) {
    return concepts.at(index);
}

bool validateQualityConcepts() noexcept {
    for (std::size_t i = 0; i < concepts.size(); ++i) {
        const auto& concept = concepts[i];
        if (!concept.id || !concept.label || !concept.definition ||
            concept.aliases == nullptr || concept.aliasCount != 20u) return false;
        for (std::size_t j = 0; j < i; ++j) {
            if (std::string_view(concept.id) == concepts[j].id) return false;
        }
        for (std::size_t j = 0; j < concept.aliasCount; ++j) {
            if (!concept.aliases[j] || std::string_view(concept.aliases[j]).empty()) return false;
            for (std::size_t k = 0; k < j; ++k) {
                if (std::string_view(concept.aliases[j]) == concept.aliases[k]) return false;
            }
        }
    }
    return true;
}

bool qualitySlugValid(const std::string& slug) noexcept {
    if (slug.empty() || slug.size() > 63u || slug.front() == '-' || slug.back() == '-') return false;
    bool previousHyphen = false;
    for (const unsigned char value : slug) {
        const bool hyphen = value == static_cast<unsigned char>('-');
        const bool alphaNumeric = (value >= 'a' && value <= 'z') || (value >= '0' && value <= '9');
        if (!hyphen && !alphaNumeric) return false;
        if (hyphen && previousHyphen) return false;
        previousHyphen = hyphen;
    }
    return true;
}

bool validateProjectQualityProfile(const ProjectQualityProfile& profile, std::string& error) {
    const auto reject = [&error](const char* message) { error = message; return false; };
    if (!text(profile.specializationId, 96u) || profile.scope.empty() || profile.exclusions.empty())
        return reject("specialization requires an id, explicit scope and exclusions");
    for (const auto& item : profile.scope) if (!text(item, 160u)) return reject("invalid specialization scope entry");
    for (const auto& item : profile.exclusions) if (!text(item, 160u)) return reject("invalid specialization exclusion");
    if (!profile.consentRequired || !profile.uncertaintyExplicit)
        return reject("interaction policy requires consent and explicit uncertainty");
    if (!text(profile.canonicalName, 128u) || !qualitySlugValid(profile.slug))
        return reject("canonical name or slug is invalid");
    if (!profile.claims.empty() && !text(profile.valueProposition, 512u))
        return reject("marketing value proposition is missing");
    std::set<std::string> claimIds;
    for (const auto& claim : profile.claims) {
        if (!text(claim.id, 96u) || !text(claim.statement, 512u) ||
            !claimIds.insert(claim.id).second || claim.evidenceRefs.empty())
            return reject("marketing claim requires a unique id, statement and evidence references");
        for (const auto& reference : claim.evidenceRefs)
            if (!text(reference, 256u)) return reject("invalid marketing evidence reference");
    }
    if (profile.formulas.empty() || profile.formulas.size() > 32u)
        return reject("one to 32 formula contracts are required");
    std::set<std::string> formulaIds;
    for (const auto& formula : profile.formulas) {
        if (!formulaValid(formula) || !formulaIds.insert(formula.id).second)
            return reject("formula requires unique id, unit, finite tolerances and deterministic policy");
    }
    if (profile.recognition) {
        const auto& recognition = *profile.recognition;
        if (!text(recognition.sourceId, 128u) || recognition.sampleCount == 0u ||
            recognition.windowDays == 0u || !std::isfinite(recognition.recognitionRate) ||
            recognition.recognitionRate < 0.0 || recognition.recognitionRate > 1.0)
            return reject("recognition requires source, positive sample/window and a rate in [0, 1]");
    }
    error.clear();
    return true;
}

bool formulaMatches(const FormulaContract& contract, double actual, double expected,
                    double* absoluteError) noexcept {
    if (absoluteError) *absoluteError = 0.0;
    if (!formulaValid(contract) || !std::isfinite(actual) || !std::isfinite(expected)) return false;
    const long double error = std::fabs(static_cast<long double>(actual) -
                                        static_cast<long double>(expected));
    const long double scale = std::max(std::fabs(static_cast<long double>(actual)),
                                       std::fabs(static_cast<long double>(expected)));
    const long double limit = static_cast<long double>(contract.absoluteTolerance) +
                              static_cast<long double>(contract.relativeTolerance) * scale;
    if (!std::isfinite(error) || !std::isfinite(limit) || error > limit) return false;
    if (absoluteError) *absoluteError = static_cast<double>(error);
    return true;
}

} // namespace ventu
