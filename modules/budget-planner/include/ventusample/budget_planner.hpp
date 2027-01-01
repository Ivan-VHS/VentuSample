#pragma once

#include <array>
#include <cstddef>
#include <string>
#include <string_view>

namespace ventu::budget {

inline constexpr std::size_t kCategoryCount = 6u;
inline constexpr int kMaximumUah = 1'000'000;
inline constexpr int kDefaultLimitUah = 500;

struct Plan {
    int limitUah{kDefaultLimitUah};
    std::array<int, kCategoryCount> allocations{};
    int plannedUah{};
    int remainingUah{kDefaultLimitUah};
    bool withinBudget{true};
};

struct Scenario {
    std::string_view id;
    std::string_view name;
    std::array<int, kCategoryCount> allocations;
};

const std::array<std::string_view, kCategoryCount>& categoryNames();
const std::array<Scenario, 7u>& scenarioCatalog();

Plan defaultPlan();
bool applyScenario(Plan& plan, std::string_view scenarioId);
bool calculate(Plan& plan, std::string* error = nullptr);

} // namespace ventu::budget
