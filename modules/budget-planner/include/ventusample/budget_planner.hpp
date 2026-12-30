#pragma once

#include <array>
#include <cstddef>
#include <string>
#include <string_view>

namespace ventu::budget {

inline constexpr std::size_t kCategoryCount = 6u;
inline constexpr int kMaximumUah = 1'000'000;

struct Scenario {
    std::string_view id;
    std::string_view name;
    std::array<int, kCategoryCount> allocations;
};

struct Plan {
    int limitUah{500};
    std::array<int, kCategoryCount> allocations{{280, 120, 0, 0, 50, 50}};
    int plannedUah{};
    int remainingUah{};
    bool withinBudget{true};
};

const std::array<std::string_view, kCategoryCount>& categoryNames();
const std::array<Scenario, 7>& scenarioCatalog();
Plan defaultPlan();
bool applyScenario(Plan& plan, std::string_view scenarioId);
bool calculate(Plan& plan, std::string* error = nullptr);

} // namespace ventu::budget
