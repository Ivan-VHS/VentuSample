#include <ventusample/budget_planner.hpp>

#include <cstdlib>
#include <iostream>
#include <string>

namespace {
void require(bool condition, const char* message) {
    if (!condition) {
        std::cerr << "FAILED: " << message << '\n';
        std::exit(EXIT_FAILURE);
    }
}

void testCatalogAndDefaultPlan() {
    const auto& categories = ventu::budget::categoryNames();
    const auto& scenarios = ventu::budget::scenarioCatalog();
    require(categories.size() == ventu::budget::kCategoryCount,
            "category labels should match the allocation shape");
    require(scenarios.size() == 7u, "scenario catalog should be stable");

    const ventu::budget::Plan plan = ventu::budget::defaultPlan();
    require(plan.limitUah == ventu::budget::kDefaultLimitUah,
            "default plan should use the documented default limit");
    require(plan.plannedUah == 0, "default plan should start with no allocation");
    require(plan.remainingUah == plan.limitUah && plan.withinBudget,
            "default plan should start balanced");
}

void testScenarioApplicationIsTransactional() {
    ventu::budget::Plan plan = ventu::budget::defaultPlan();
    require(ventu::budget::applyScenario(plan, "weekly"),
            "known scenario should apply");
    require(plan.plannedUah == 500 && plan.remainingUah == 0 && plan.withinBudget,
            "weekly scenario should reconcile to the default limit");

    const auto previousAllocations = plan.allocations;
    require(!ventu::budget::applyScenario(plan, "unknown-scenario"),
            "unknown scenario should be rejected");
    require(plan.allocations == previousAllocations,
            "rejected scenario must not partially modify the plan");

    plan.limitUah = 100;
    require(ventu::budget::applyScenario(plan, "groceries"),
            "valid scenario may be applied even when it exceeds the limit");
    require(plan.plannedUah == 500 && plan.remainingUah == -400 && !plan.withinBudget,
            "over-budget scenario should remain visible as an explicit deficit");
}

void testCalculationBoundsAndErrorReset() {
    ventu::budget::Plan plan = ventu::budget::defaultPlan();
    std::string error = "stale error";
    plan.limitUah = 100;
    plan.allocations[0] = 125;
    plan.allocations[1] = 25;
    require(ventu::budget::calculate(plan, &error),
            "valid integer allocations should calculate");
    require(error.empty(), "successful calculation should clear stale diagnostics");
    require(plan.plannedUah == 150 && plan.remainingUah == -50 && !plan.withinBudget,
            "valid over-budget plans should produce a negative remainder");

    plan.limitUah = -1;
    require(!ventu::budget::calculate(plan, &error),
            "negative limit should be rejected");
    require(!error.empty(), "invalid limit should return a diagnostic");

    plan.limitUah = ventu::budget::kMaximumUah + 1;
    require(!ventu::budget::calculate(plan, &error),
            "limit above the supported ceiling should be rejected");

    plan.limitUah = ventu::budget::kMaximumUah;
    plan.allocations[0] = -1;
    require(!ventu::budget::calculate(plan, &error),
            "negative allocation should be rejected");

    plan.allocations[0] = ventu::budget::kMaximumUah + 1;
    require(!ventu::budget::calculate(plan, &error),
            "allocation above the supported ceiling should be rejected");
}

void testMaximumAllocationTotalDoesNotOverflow() {
    ventu::budget::Plan plan = ventu::budget::defaultPlan();
    plan.limitUah = ventu::budget::kMaximumUah;
    plan.allocations.fill(ventu::budget::kMaximumUah);
    require(ventu::budget::calculate(plan),
            "six maximum allocations should remain representable");
    require(plan.plannedUah == 6 * ventu::budget::kMaximumUah,
            "maximum total should preserve all six categories");
    require(plan.remainingUah == -5 * ventu::budget::kMaximumUah && !plan.withinBudget,
            "maximum total should remain an explicit over-budget state");
}
} // namespace

int main() {
    testCatalogAndDefaultPlan();
    testScenarioApplicationIsTransactional();
    testCalculationBoundsAndErrorReset();
    testMaximumAllocationTotalDoesNotOverflow();
    std::cout << "VentuSample budget planner tests passed.\n";
    return 0;
}
