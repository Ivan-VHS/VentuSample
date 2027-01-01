#include "budget_planner_dialog.hpp"

#include <QComboBox>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QSpinBox>
#include <QVBoxLayout>

#include <string>

namespace ventu {
namespace {

QString asQString(std::string_view value) {
    return QString::fromUtf8(value.data(), static_cast<qsizetype>(value.size()));
}

QSpinBox* makeMoneySpin(QWidget* parent, const QString& accessibleName) {
    auto* spin = new QSpinBox(parent);
    spin->setRange(0, budget::kMaximumUah);
    spin->setSingleStep(10);
    spin->setSuffix(QStringLiteral(" грн"));
    spin->setAlignment(Qt::AlignRight);
    spin->setAccessibleName(accessibleName);
    return spin;
}

} // namespace

BudgetPlannerDialog::BudgetPlannerDialog(QWidget* parent)
    : QDialog(parent), plan_(budget::defaultPlan()) {
    setWindowTitle(QStringLiteral("Планировщик бюджета"));
    setModal(true);
    setMinimumWidth(440);

    auto* root = new QVBoxLayout(this);
    auto* heading = new QLabel(QStringLiteral("Распределение бюджета"), this);
    QFont headingFont = heading->font();
    headingFont.setPointSize(headingFont.pointSize() + 2);
    headingFont.setBold(true);
    heading->setFont(headingFont);
    root->addWidget(heading);

    auto* description = new QLabel(
        QStringLiteral("Укажите месячный лимит, распределите суммы по категориям "
                       "и сравните готовые сценарии. Все значения указаны в гривнах."),
        this);
    description->setWordWrap(true);
    root->addWidget(description);

    auto* form = new QFormLayout();
    limitSpin_ = makeMoneySpin(this, QStringLiteral("Общий бюджет в гривнах"));
    form->addRow(QStringLiteral("Общий лимит:"), limitSpin_);
    root->addLayout(form);

    auto* categories = new QGridLayout();
    categories->setColumnStretch(0, 1);
    categories->setColumnStretch(1, 0);
    for (std::size_t index = 0u; index < budget::kCategoryCount; ++index) {
        auto* name = new QLabel(asQString(budget::categoryNames()[index]), this);
        const QString accessibleName =
            QStringLiteral("Сумма категории: %1").arg(name->text());
        allocationSpins_[index] = makeMoneySpin(this, accessibleName);
        categories->addWidget(name, static_cast<int>(index), 0);
        categories->addWidget(allocationSpins_[index], static_cast<int>(index), 1);
        connect(allocationSpins_[index], qOverload<int>(&QSpinBox::valueChanged),
                this, [this](int) {
                    readControls();
                    refreshSummary();
                });
    }
    root->addLayout(categories);

    auto* scenarioRow = new QHBoxLayout();
    scenarioBox_ = new QComboBox(this);
    scenarioBox_->setAccessibleName(QStringLiteral("Готовые сценарии распределения"));
    for (const auto& scenario : budget::scenarioCatalog()) {
        scenarioBox_->addItem(asQString(scenario.title),
                              QString::fromLatin1(scenario.id.data(),
                                                  static_cast<qsizetype>(scenario.id.size())));
    }
    auto* applyScenarioButton =
        new QPushButton(QStringLiteral("Применить сценарий"), this);
    scenarioRow->addWidget(scenarioBox_, 1);
    scenarioRow->addWidget(applyScenarioButton);
    root->addLayout(scenarioRow);
    connect(applyScenarioButton, &QPushButton::clicked,
            this, [this] { applySelectedScenario(); });

    auto* summary = new QFormLayout();
    totalLabel_ = new QLabel(this);
    remainingLabel_ = new QLabel(this);
    statusLabel_ = new QLabel(this);
    statusLabel_->setWordWrap(true);
    summary->addRow(QStringLiteral("Распределено:"), totalLabel_);
    summary->addRow(QStringLiteral("Баланс:"), remainingLabel_);
    summary->addRow(QStringLiteral("Состояние:"), statusLabel_);
    root->addLayout(summary);

    auto* footer = new QHBoxLayout();
    auto* resetButton = new QPushButton(QStringLiteral("Сбросить"), this);
    auto* closeButtons = new QDialogButtonBox(QDialogButtonBox::Close, this);
    footer->addWidget(resetButton);
    footer->addStretch(1);
    footer->addWidget(closeButtons);
    root->addLayout(footer);

    connect(resetButton, &QPushButton::clicked, this, [this] { resetPlan(); });
    connect(closeButtons, &QDialogButtonBox::rejected, this, &QDialog::reject);
    connect(limitSpin_, qOverload<int>(&QSpinBox::valueChanged), this, [this](int) {
        readControls();
        refreshSummary();
    });

    writeControls();
    refreshSummary();
}

void BudgetPlannerDialog::readControls() {
    if (limitSpin_ == nullptr) return;
    plan_.limitUah = limitSpin_->value();
    for (std::size_t index = 0u; index < budget::kCategoryCount; ++index) {
        plan_.allocations[index] = allocationSpins_[index]->value();
    }
}

void BudgetPlannerDialog::writeControls() {
    limitSpin_->setValue(plan_.limitUah);
    for (std::size_t index = 0u; index < budget::kCategoryCount; ++index) {
        allocationSpins_[index]->setValue(plan_.allocations[index]);
    }
}

void BudgetPlannerDialog::refreshSummary() {
    std::string error;
    if (!budget::calculate(plan_, &error)) {
        statusLabel_->setText(QString::fromUtf8(error.c_str()));
        return;
    }

    totalLabel_->setText(QStringLiteral("%1 грн").arg(plan_.plannedUah));
    if (plan_.remainingUah >= 0) {
        remainingLabel_->setText(QStringLiteral("Остаток: %1 грн")
                                     .arg(plan_.remainingUah));
        statusLabel_->setText(QStringLiteral("В пределах установленного лимита."));
    } else {
        remainingLabel_->setText(QStringLiteral("Превышение: %1 грн")
                                     .arg(-plan_.remainingUah));
        statusLabel_->setText(QStringLiteral("План превышает установленный лимит."));
    }
}

void BudgetPlannerDialog::applySelectedScenario() {
    readControls();
    const std::string scenarioId = scenarioBox_->currentData().toString().toStdString();
    if (!budget::applyScenario(plan_, scenarioId)) {
        statusLabel_->setText(QStringLiteral("Не удалось применить сценарий."));
        return;
    }
    writeControls();
    refreshSummary();
}

void BudgetPlannerDialog::resetPlan() {
    plan_ = budget::defaultPlan();
    writeControls();
    refreshSummary();
    scenarioBox_->setCurrentIndex(0);
}

void showBudgetPlanner(QWidget* parent) {
    BudgetPlannerDialog dialog(parent);
    dialog.exec();
}

} // namespace ventu
