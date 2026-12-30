#include <ventusample/budget_planner.hpp>

#include <cassert>
#include <iostream>

int main() {
    using namespace ventu::budget;
    auto plan = defaultPlan();
    assert(plan.limitUah == 500);
    assert(plan.plannedUah == 500);
    assert(plan.remainingUah == 0);
    assert(plan.withinBudget);

    assert(applyScenario(plan, "coffee"));
    assert(plan.allocations[4] == 460);
    assert(plan.allocations[5] == 40);
    assert(plan.plannedUah == 500);

    plan.allocations[4] = 0;
    plan.allocations[5] = 0;
    plan.allocations[0] = 350;
    plan.allocations[1] = 200;
    assert(calculate(plan));
    assert(plan.plannedUah == 550);
    assert(plan.remainingUah == -50);
    assert(!plan.withinBudget);

    const auto previousAllocations = plan.allocations;
    const int previousPlanned = plan.plannedUah;
    const int previousRemaining = plan.remainingUah;
    assert(!applyScenario(plan, "unknown"));
    assert(plan.allocations == previousAllocations);
    assert(plan.plannedUah == previousPlanned);
    assert(plan.remainingUah == previousRemaining);

    plan.limitUah = -1;
    const auto invalidLimitAllocations = plan.allocations;
    assert(!applyScenario(plan, "weekly"));
    assert(plan.allocations == invalidLimitAllocations);

    std::string error;
    assert(!calculate(plan, &error));
    assert(!error.empty());

    std::cout << "VentuSample budget planner tests: PASS\n";
    return 0;
}
