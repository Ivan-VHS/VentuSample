#include "budget_planner_dialog.hpp"

#include <ventusample/budget_planner.hpp>

#include <QAbstractButton>
#include <QComboBox>
#include <QDialog>
#include <QDialogButtonBox>
#include <QFont>
#include <QFormLayout>
#include <QGridLayout>
#include <QGroupBox>
#include <QLabel>
#include <QSignalBlocker>
#include <QSpinBox>
#include <QVBoxLayout>

#include <array>
#include <string>

namespace ventu {

void showBudgetPlanner(QWidget* parent) {
    using namespace budget;

    QDialog dialog(parent);
    dialog.setWindowTitle(QStringLiteral("Ventu · Планировщик бюджета"));
    dialog.setMinimumSize(560, 620);
    dialog.setModal(true);

    auto* root = new QVBoxLayout(&dialog);
    root->setContentsMargins(24, 24, 24, 20);
    root->setSpacing(16);

    auto* title = new QLabel(QStringLiteral("Планирование распределения"), &dialog);
    QFont titleFont = title->font();
    titleFont.setPointSize(titleFont.pointSize() + 3);
    titleFont.setBold(true);
    title->setFont(titleFont);
    root->addWidget(title);

    auto* description = new QLabel(
        QStringLiteral("Распредели доступную сумму по категориям. Сценарий можно изменить "
                       "в любой момент — ручные значения останутся редактируемыми."),
        &dialog);
    description->setWordWrap(true);
    root->addWidget(description);

    Plan plan = defaultPlan();
    auto* form = new QFormLayout();
    auto* limit = new QSpinBox(&dialog);
    limit->setRange(0, kMaximumUah);
    limit->setSingleStep(50);
    limit->setValue(plan.limitUah);
    limit->setSuffix(QStringLiteral(" грн"));
    limit->setAccessibleName(QStringLiteral("Общий лимит бюджета"));

    auto* scenario = new QComboBox(&dialog);
    scenario->setAccessibleName(QStringLiteral("Сценарий распределения"));
    for (const auto& item : scenarioCatalog()) {
        scenario->addItem(
            QString::fromUtf8(item.name.data(), static_cast<int>(item.name.size())),
            QString::fromLatin1(item.id.data(), static_cast<int>(item.id.size())));
    }
    form->addRow(QStringLiteral("Сценарий"), scenario);
    form->addRow(QStringLiteral("Лимит"), limit);
    root->addLayout(form);

    auto* group = new QGroupBox(QStringLiteral("Категории расходов"), &dialog);
    auto* grid = new QGridLayout(group);
    grid->setColumnStretch(0, 1);
    grid->addWidget(new QLabel(QStringLiteral("Категория"), group), 0, 0);
    grid->addWidget(new QLabel(QStringLiteral("Сумма"), group), 0, 1);

    std::array<QSpinBox*, kCategoryCount> amounts{};
    for (std::size_t index = 0; index < kCategoryCount; ++index) {
        auto* label = new QLabel(
            QString::fromUtf8(categoryNames()[index].data(),
                              static_cast<int>(categoryNames()[index].size())), group);
        auto* value = new QSpinBox(group);
        value->setRange(0, kMaximumUah);
        value->setSingleStep(10);
        value->setSuffix(QStringLiteral(" грн"));
        value->setValue(plan.allocations[index]);
        value->setAccessibleName(label->text());
        label->setBuddy(value);
        amounts[index] = value;
        grid->addWidget(label, static_cast<int>(index) + 1, 0);
        grid->addWidget(value, static_cast<int>(index) + 1, 1);
    }
    root->addWidget(group);

    auto* summary = new QLabel(&dialog);
    summary->setWordWrap(true);
    summary->setMinimumHeight(56);
    summary->setObjectName(QStringLiteral("budgetPlannerSummary"));
    root->addWidget(summary);

    auto refresh = [&] {
        plan.limitUah = limit->value();
        for (std::size_t index = 0; index < kCategoryCount; ++index)
            plan.allocations[index] = amounts[index]->value();

        std::string error;
        if (!calculate(plan, &error)) {
            summary->setText(QString::fromStdString(error));
            return;
        }

        const QString allocation = QString::number(plan.plannedUah);
        const QString cap = QString::number(plan.limitUah);
        if (plan.withinBudget) {
            summary->setText(QStringLiteral("Распределено: %1 грн из %2 грн · Остаток: %3 грн")
                .arg(allocation, cap, QString::number(plan.remainingUah)));
        } else {
            summary->setText(QStringLiteral("Распределено: %1 грн из %2 грн · Превышение: %3 грн")
                .arg(allocation, cap, QString::number(-plan.remainingUah)));
        }
    };

    QObject::connect(limit, &QSpinBox::valueChanged, &dialog, refresh);
    for (auto* value : amounts)
        QObject::connect(value, &QSpinBox::valueChanged, &dialog, refresh);

    QObject::connect(scenario, QOverload<int>::of(&QComboBox::currentIndexChanged),
        &dialog, [&](int index) {
            if (index < 0) return;
            plan.limitUah = limit->value();
            const std::string selected = scenario->currentData().toString().toStdString();
            if (!applyScenario(plan, selected)) return;
            for (std::size_t item = 0; item < kCategoryCount; ++item) {
                const QSignalBlocker blocker(amounts[item]);
                amounts[item]->setValue(plan.allocations[item]);
            }
            refresh();
        });

    auto* buttons = new QDialogButtonBox(
        QDialogButtonBox::Reset | QDialogButtonBox::Close, &dialog);
    QObject::connect(buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
    QObject::connect(buttons, &QDialogButtonBox::clicked, &dialog,
        [&](QAbstractButton* button) {
            if (buttons->buttonRole(button) != QDialogButtonBox::ResetRole) return;
            const Plan initial = defaultPlan();
            {
                const QSignalBlocker limitBlocker(limit);
                const QSignalBlocker scenarioBlocker(scenario);
                limit->setValue(initial.limitUah);
                scenario->setCurrentIndex(0);
            }
            for (std::size_t index = 0; index < kCategoryCount; ++index) {
                const QSignalBlocker blocker(amounts[index]);
                amounts[index]->setValue(initial.allocations[index]);
            }
            refresh();
        });
    root->addWidget(buttons);

    refresh();
    dialog.exec();
}

} // namespace ventu
