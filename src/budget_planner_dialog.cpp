#include "budget_planner_dialog.hpp"

#include <ventusample/budget_planner.hpp>

#include <QComboBox>
#include <QDialog>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QGridLayout>
#include <QLabel>
#include <QSpinBox>
#include <QVBoxLayout>

#include <array>
#include <string>
#include <string_view>

namespace ventu {
namespace {

QString asQString(std::string_view value) {
    const std::string text(value);
    return QString::fromUtf8(text.c_str());
}

class BudgetPlannerDialog final : public QDialog {
public:
    explicit BudgetPlannerDialog(QWidget* parent)
        : QDialog(parent), plan_(budget::defaultPlan()) {
        setWindowTitle(QStringLiteral("Планировщик бюджета"));
        setMinimumWidth(520);

        auto* root = new QVBoxLayout(this);
        auto* intro = new QLabel(
            QStringLiteral("Распределите лимит между шестью категориями. "
                           "Значения хранятся только в этой сессии."),
            this);
        intro->setWordWrap(true);
        root->addWidget(intro);

        auto* form = new QFormLayout;
        limit_ = new QSpinBox(this);
        limit_->setRange(0, budget::kMaximumUah);
        limit_->setValue(plan_.limitUah);
        limit_->setSuffix(QStringLiteral(" грн"));
        limit_->setMinimumHeight(44);
        form->addRow(QStringLiteral("Общий лимит"), limit_);
        root->addLayout(form);

        scenarios_ = new QComboBox(this);
        scenarios_->addItem(QStringLiteral("Выбрать готовый сценарий…"), QString{});
        for (const auto& scenario : budget::scenarioCatalog()) {
            scenarios_->addItem(asQString(scenario.label), asQString(scenario.id));
        }
        scenarios_->setMinimumHeight(44);
        root->addWidget(scenarios_);

        auto* grid = new QGridLayout;
        grid->addWidget(new QLabel(QStringLiteral("Категория"), this), 0, 0);
        grid->addWidget(new QLabel(QStringLiteral("Сумма"), this), 0, 1);
        const auto& names = budget::categoryNames();
        for (std::size_t i = 0; i < amounts_.size(); ++i) {
            grid->addWidget(new QLabel(asQString(names[i]), this),
                            static_cast<int>(i + 1), 0);
            amounts_[i] = new QSpinBox(this);
            amounts_[i]->setRange(0, budget::kMaximumUah);
            amounts_[i]->setValue(plan_.allocations[i]);
            amounts_[i]->setSuffix(QStringLiteral(" грн"));
            amounts_[i]->setMinimumHeight(44);
            grid->addWidget(amounts_[i], static_cast<int>(i + 1), 1);
            connect(amounts_[i], &QSpinBox::valueChanged, this,
                    [this](int) { recalculate(); });
        }
        root->addLayout(grid);

        summary_ = new QLabel(this);
        summary_->setWordWrap(true);
        root->addWidget(summary_);

        connect(limit_, &QSpinBox::valueChanged, this,
                [this](int) { recalculate(); });
        connect(scenarios_, &QComboBox::activated, this, [this](int index) {
            const QString id = scenarios_->itemData(index).toString();
            if (id.isEmpty()) return;
            auto candidate = plan_;
            if (!budget::applyScenario(candidate, id.toStdString())) return;
            plan_ = candidate;
            syncControls();
            recalculate();
        });

        auto* buttons = new QDialogButtonBox(QDialogButtonBox::Close, this);
        connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
        root->addWidget(buttons);
        recalculate();
    }

private:
    void syncControls() {
        limit_->blockSignals(true);
        limit_->setValue(plan_.limitUah);
        limit_->blockSignals(false);
        for (std::size_t i = 0; i < amounts_.size(); ++i) {
            amounts_[i]->blockSignals(true);
            amounts_[i]->setValue(plan_.allocations[i]);
            amounts_[i]->blockSignals(false);
        }
    }

    void recalculate() {
        plan_.limitUah = limit_->value();
        for (std::size_t i = 0; i < amounts_.size(); ++i) {
            plan_.allocations[i] = amounts_[i]->value();
        }
        std::string error;
        if (!budget::calculate(plan_, &error)) {
            summary_->setText(QString::fromUtf8(error.c_str()));
            return;
        }
        const QString state = plan_.withinBudget
            ? QStringLiteral("В пределах лимита")
            : QStringLiteral("Превышение лимита");
        summary_->setText(
            QStringLiteral("Запланировано: %1 грн · Остаток: %2 грн\n%3")
                .arg(plan_.plannedUah)
                .arg(plan_.remainingUah)
                .arg(state));
    }

    budget::Plan plan_;
    QSpinBox* limit_{};
    QComboBox* scenarios_{};
    std::array<QSpinBox*, budget::kCategoryCount> amounts_{};
    QLabel* summary_{};
};

} // namespace

void showBudgetPlanner(QWidget* parent) {
    BudgetPlannerDialog dialog(parent);
    dialog.exec();
}

} // namespace ventu
