#pragma once

#include <ventusample/budget_planner.hpp>

#include <QDialog>

#include <array>

class QComboBox;
class QLabel;
class QSpinBox;
class QWidget;

namespace ventu {

class BudgetPlannerDialog final : public QDialog {
public:
    explicit BudgetPlannerDialog(QWidget* parent = nullptr);

private:
    void readControls();
    void writeControls();
    void refreshSummary();
    void applySelectedScenario();
    void resetPlan();

    budget::Plan plan_;
    QSpinBox* limitSpin_{};
    std::array<QSpinBox*, budget::kCategoryCount> allocationSpins_{};
    QComboBox* scenarioBox_{};
    QLabel* totalLabel_{};
    QLabel* remainingLabel_{};
    QLabel* statusLabel_{};
};

void showBudgetPlanner(QWidget* parent = nullptr);

} // namespace ventu
