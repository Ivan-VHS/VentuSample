#include "budget_planner_dialog.hpp"

#include <ventusample/budget_planner.hpp>

#include <QByteArray>
#include <QComboBox>
#include <QDialog>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QSignalBlocker>
#include <QSpinBox>
#include <QString>
#include <QVBoxLayout>
#include <QWidget>

#include <array>
#include <string>

namespace ventu {
namespace {

QString textFromUtf8(std::string_view value) {
    return QString::fromUtf8(value.data(), static_cast<qsizetype>(value.size()));
}

class BudgetPlannerDialog final : public QDialog {
public:
    explicit BudgetPlannerDialog(QWidget* parent)
        : QDialog(parent), plan_(budget::defaultPlan()) {
        setWindowTitle(QStringLiteral("VentuSample · Планировщик бюджета"));
        setModal(true);
        resize(520, 500);
        setMinimumWidth(440);
        setStyleSheet(QStringLiteral(
            "QDialog{background:#0B0B0B;color:#F5F5F5;}"
            "QLabel{color:#F5F5F5;}"
            "QSpinBox,QComboBox{background:#151515;color:#FFFFFF;"
            "border:1px solid #D6B94A;border-radius:5px;padding:5px;}"
            "QSpinBox:focus,QComboBox:focus{border:1px solid #FFE17A;}"
            "QPushButton{background:#151515;color:#FFFFFF;"
            "border:1px solid #D6B94A;border-radius:5px;padding:7px 14px;}"
            "QPushButton:hover{background:#29230F;border-color:#FFE17A;}"
        ));

        auto* root = new QVBoxLayout(this);
        auto* intro = new QLabel(
            QStringLiteral("Распределите доступный бюджет по категориям. "
                           "Планировщик показывает остаток и не меняет суммы автоматически."));
        intro->setWordWrap(true);
        root->addWidget(intro);

        auto* form = new QFormLayout;
        limit_ = new QSpinBox(this);
        limit_->setRange(0, budget::kMaximumUah);
        limit_->setValue(plan_.limitUah);
        limit_->setSuffix(QStringLiteral(" грн"));
        limit_->setAccessibleName(QStringLiteral("Общий бюджет"));
        form->addRow(QStringLiteral("Общий бюджет"), limit_);

        const auto& categories = budget::categoryNames();
        for (std::size_t index = 0u; index < categories.size(); ++index) {
            auto* amount = new QSpinBox(this);
            amount->setRange(0, budget::kMaximumUah);
            amount->setValue(plan_.allocations[index]);
            amount->setSuffix(QStringLiteral(" грн"));
            amount->setAccessibleName(textFromUtf8(categories[index]));
            allocations_[index] = amount;
            form->addRow(textFromUtf8(categories[index]), amount);
        }
        root->addLayout(form);

        auto* scenarioRow = new QHBoxLayout;
        scenarioRow->addWidget(new QLabel(QStringLiteral("Готовый сценарий"), this));
        scenarios_ = new QComboBox(this);
        scenarios_->addItem(QStringLiteral("Выберите сценарий…"), QString{});
        for (const auto& scenario : budget::scenarioCatalog()) {
            scenarios_->addItem(textFromUtf8(scenario.name), textFromUtf8(scenario.id));
        }
        scenarios_->setAccessibleName(QStringLiteral("Готовые сценарии бюджета"));
        scenarioRow->addWidget(scenarios_, 1);
        root->addLayout(scenarioRow);

        auto* totals = new QFormLayout;
        planned_ = new QLabel(this);
        remaining_ = new QLabel(this);
        status_ = new QLabel(this);
        planned_->setTextInteractionFlags(Qt::TextSelectableByMouse);
        remaining_->setTextInteractionFlags(Qt::TextSelectableByMouse);
        status_->setWordWrap(true);
        totals->addRow(QStringLiteral("Распределено"), planned_);
        totals->addRow(QStringLiteral("Остаток"), remaining_);
        totals->addRow(QStringLiteral("Состояние"), status_);
        root->addLayout(totals);

        auto* buttons = new QDialogButtonBox(QDialogButtonBox::Close, this);
        root->addWidget(buttons);

        connect(limit_, &QSpinBox::valueChanged, this, [this] { refreshSummary(); });
        for (auto* amount : allocations_) {
            connect(amount, &QSpinBox::valueChanged, this, [this] { refreshSummary(); });
        }
        connect(scenarios_, &QComboBox::activated, this, [this](int index) {
            applySelectedScenario(index);
        });
        connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
        connect(buttons, &QDialogButtonBox::accepted, this, &QDialog::accept);

        refreshSummary();
    }

private:
    void applySelectedScenario(int index) {
        if (index <= 0) return;
        const QByteArray scenarioId = scenarios_->currentData().toString().toUtf8();
        const std::string_view id(scenarioId.constData(),
                                  static_cast<std::size_t>(scenarioId.size()));
        if (!budget::applyScenario(plan_, id)) {
            status_->setText(QStringLiteral("Не удалось применить сценарий."));
            return;
        }

        for (std::size_t item = 0u; item < allocations_.size(); ++item) {
            const QSignalBlocker blocker(allocations_[item]);
            allocations_[item]->setValue(plan_.allocations[item]);
        }
        {
            const QSignalBlocker blocker(scenarios_);
            scenarios_->setCurrentIndex(0);
        }
        refreshSummary();
    }

    void refreshSummary() {
        plan_.limitUah = limit_->value();
        for (std::size_t index = 0u; index < allocations_.size(); ++index) {
            plan_.allocations[index] = allocations_[index]->value();
        }

        std::string error;
        if (!budget::calculate(plan_, &error)) {
            status_->setText(QString::fromStdString(error));
            return;
        }

        planned_->setText(QStringLiteral("%1 грн").arg(plan_.plannedUah));
        remaining_->setText(QStringLiteral("%1 грн").arg(plan_.remainingUah));
        if (plan_.withinBudget) {
            status_->setText(QStringLiteral("В пределах бюджета"));
            status_->setStyleSheet(QStringLiteral("color: #F5F5F5; font-weight: 600;"));
        } else {
            status_->setText(QStringLiteral("Превышение бюджета: %1 грн")
                                 .arg(-plan_.remainingUah));
            status_->setStyleSheet(QStringLiteral("color: #FFE17A; font-weight: 600;"));
        }
    }

    budget::Plan plan_;
    QSpinBox* limit_{};
    std::array<QSpinBox*, budget::kCategoryCount> allocations_{};
    QComboBox* scenarios_{};
    QLabel* planned_{};
    QLabel* remaining_{};
    QLabel* status_{};
};

} // namespace

void showBudgetPlanner(QWidget* parent) {
    BudgetPlannerDialog dialog(parent);
    dialog.exec();
}

} // namespace ventu
