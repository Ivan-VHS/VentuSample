#pragma once

#include <ventusample/budget_planner.hpp>

#include <QDialog>

#include <array>

class QLabel;
class QComboBox;
class QSpinBox;
class QProgressBar;

class BudgetPlannerDialog final : public QDialog {
public:
    explicit BudgetPlannerDialog(QWidget* parent = nullptr);

private:
    void refreshSummary();
    void applyScenario(int index);
    void syncControls();

    ventu::budget::Plan plan_;
    QComboBox* scenarioBox_{};
    QSpinBox* limitSpin_{};
    std::array<QSpinBox*, ventu::budget::kCategoryCount> amountSpins_{};
    QLabel* plannedLabel_{};
    QLabel* remainingLabel_{};
    QLabel* statusLabel_{};
    QProgressBar* usageBar_{};
};
