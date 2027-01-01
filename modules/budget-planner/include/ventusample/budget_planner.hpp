#pragma once

#include <array>
#include <cstddef>
#include <string>
#include <string_view>

namespace ventu::budget {

inline constexpr std::size_t kCategoryCount = 6u;
inline constexpr int kMaximumUah = 1'000'000;

struct Scenario final {
    std::string_view id;
    std::string_view title;
    std::array<int, kCategoryCount> allocations;
};

struct Plan final {
    int limitUah{500};
    std::array<int, kCategoryCount> allocations{{280, 120, 0, 0, 50, 50}};
    int plannedUah{500};
    int remainingUah{0};
    bool withinBudget{true};
};

[[nodiscard]] const std::array<std::string_view, kCategoryCount>& categoryNames();
[[nodiscard]] const std::array<Scenario, 7u>& scenarioCatalog();
[[nodiscard]] Plan defaultPlan();
[[nodiscard]] bool applyScenario(Plan& plan, std::string_view scenarioId);
[[nodiscard]] bool calculate(Plan& plan, std::string* error = nullptr);

} // namespace ventu::budget
