#include "budget_planner_dialog.hpp"

#include <QComboBox>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QGridLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QProgressBar>
#include <QSignalBlocker>
#include <QSpinBox>
#include <QVBoxLayout>

#include <algorithm>
#include <cstdint>
#include <string>

namespace {
QString fromUtf8(std::string_view value) {
    return QString::fromUtf8(value.data(), static_cast<qsizetype>(value.size()));
}
} // namespace

BudgetPlannerDialog::BudgetPlannerDialog(QWidget* parent)
    : QDialog(parent), plan_(ventu::budget::defaultPlan()) {
    setWindowTitle(QStringLiteral("VentuSample · Планировщик бюджета"));
    setMinimumSize(680, 520);
    resize(760, 590);
    setModal(true);

    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(24, 22, 24, 20);
    root->setSpacing(14);

    auto* heading = new QLabel(QStringLiteral("ПЛАНИРОВЩИК БЮДЖЕТА"), this);
    heading->setStyleSheet(QStringLiteral("font-size:22px;font-weight:800;color:#FFFFFF;letter-spacing:1px;"));
    auto* subtitle = new QLabel(
        QStringLiteral("Распредели лимит по категориям. Все суммы пересчитываются сразу; превышение бюджета видно до подтверждения."),
        this);
    subtitle->setWordWrap(true);
    subtitle->setStyleSheet(QStringLiteral("color:#AEB6C2;font-size:12px;"));
    root->addWidget(heading);
    root->addWidget(subtitle);

    auto* scenarioGroup = new QGroupBox(QStringLiteral("ГОТОВЫЕ СЦЕНАРИИ"), this);
    auto* scenarioLayout = new QFormLayout(scenarioGroup);
    scenarioBox_ = new QComboBox(scenarioGroup);
    scenarioBox_->addItem(QStringLiteral("Своя раскладка"), QString());
    for (const auto& scenario : ventu::budget::scenarioCatalog()) {
        scenarioBox_->addItem(fromUtf8(scenario.title), fromUtf8(scenario.id));
    }
    scenarioBox_->setAccessibleName(QStringLiteral("Сценарий распределения бюджета"));
    scenarioLayout->addRow(QStringLiteral("Шаблон"), scenarioBox_);
    root->addWidget(scenarioGroup);

    auto* allocationGroup = new QGroupBox(QStringLiteral("РАСПРЕДЕЛЕНИЕ В ГРИВНАХ"), this);
    auto* allocationLayout = new QGridLayout(allocationGroup);
    allocationLayout->setColumnStretch(0, 1);
    allocationLayout->setColumnStretch(1, 0);
    auto* limitLabel = new QLabel(QStringLiteral("Общий лимит"), allocationGroup);
    limitSpin_ = new QSpinBox(allocationGroup);
    limitSpin_->setRange(0, ventu::budget::kMaximumUah);
    limitSpin_->setValue(plan_.limitUah);
    limitSpin_->setSuffix(QStringLiteral(" ₴"));
    limitSpin_->setAccessibleName(QStringLiteral("Общий бюджетный лимит в гривнах"));
    allocationLayout->addWidget(limitLabel, 0, 0);
    allocationLayout->addWidget(limitSpin_, 0, 1);

    const auto& categories = ventu::budget::categoryNames();
    for (std::size_t index = 0; index < ventu::budget::kCategoryCount; ++index) {
        auto* label = new QLabel(fromUtf8(categories[index]), allocationGroup);
        auto* spin = new QSpinBox(allocationGroup);
        spin->setRange(0, ventu::budget::kMaximumUah);
        spin->setValue(plan_.allocations[index]);
        spin->setSuffix(QStringLiteral(" ₴"));
        spin->setAccessibleName(fromUtf8(categories[index]));
        amountSpins_[index] = spin;
        const int row = static_cast<int>(index) + 1;
        allocationLayout->addWidget(label, row, 0);
        allocationLayout->addWidget(spin, row, 1);
        connect(spin, qOverload<int>(&QSpinBox::valueChanged), this, [this, index](int value) {
            plan_.allocations[index] = value;
            const QSignalBlocker blocker(scenarioBox_);
            scenarioBox_->setCurrentIndex(0);
            refreshSummary();
        });
    }
    root->addWidget(allocationGroup);

    auto* summaryGroup = new QGroupBox(QStringLiteral("СВОДКА"), this);
    auto* summaryLayout = new QVBoxLayout(summaryGroup);
    auto* figures = new QHBoxLayout();
    auto* plannedColumn = new QVBoxLayout();
    auto* remainingColumn = new QVBoxLayout();
    auto* plannedCaption = new QLabel(QStringLiteral("ЗАПЛАНИРОВАНО"), summaryGroup);
    auto* remainingCaption = new QLabel(QStringLiteral("ОСТАТОК"), summaryGroup);
    plannedLabel_ = new QLabel(summaryGroup);
    remainingLabel_ = new QLabel(summaryGroup);
    plannedLabel_->setStyleSheet(QStringLiteral("font-size:24px;font-weight:800;color:#FFFFFF;"));
    remainingLabel_->setStyleSheet(QStringLiteral("font-size:24px;font-weight:800;color:#FFD700;"));
    plannedColumn->addWidget(plannedCaption);
    plannedColumn->addWidget(plannedLabel_);
    remainingColumn->addWidget(remainingCaption);
    remainingColumn->addWidget(remainingLabel_);
    figures->addLayout(plannedColumn, 1);
    figures->addLayout(remainingColumn, 1);
    summaryLayout->addLayout(figures);
    usageBar_ = new QProgressBar(summaryGroup);
    usageBar_->setRange(0, 100);
    usageBar_->setTextVisible(true);
    usageBar_->setFormat(QStringLiteral("Использовано %p% лимита"));
    summaryLayout->addWidget(usageBar_);
    statusLabel_ = new QLabel(summaryGroup);
    statusLabel_->setWordWrap(true);
    summaryLayout->addWidget(statusLabel_);
    root->addWidget(summaryGroup);

    auto* buttons = new QDialogButtonBox(QDialogButtonBox::Close, this);
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
    connect(buttons, &QDialogButtonBox::accepted, this, &QDialog::accept);
    root->addWidget(buttons);

    connect(limitSpin_, qOverload<int>(&QSpinBox::valueChanged), this, [this](int value) {
        plan_.limitUah = value;
        refreshSummary();
    });
    connect(scenarioBox_, qOverload<int>(&QComboBox::currentIndexChanged),
            this, [this](int index) { applyScenario(index); });

    refreshSummary();
}

void BudgetPlannerDialog::applyScenario(int index) {
    if (index <= 0) return;
    const std::string id = scenarioBox_->currentData().toString().toStdString();
    if (!ventu::budget::applyScenario(plan_, id)) {
        statusLabel_->setText(QStringLiteral("Не удалось применить сценарий: текущий лимит или данные некорректны."));
        return;
    }
    syncControls();
    refreshSummary();
}

void BudgetPlannerDialog::syncControls() {
    {
        const QSignalBlocker blocker(limitSpin_);
        limitSpin_->setValue(plan_.limitUah);
    }
    for (std::size_t index = 0; index < amountSpins_.size(); ++index) {
        const QSignalBlocker blocker(amountSpins_[index]);
        amountSpins_[index]->setValue(plan_.allocations[index]);
    }
}

void BudgetPlannerDialog::refreshSummary() {
    std::string error;
    if (!ventu::budget::calculate(plan_, &error)) {
        statusLabel_->setText(QString::fromStdString(error));
        return;
    }
    plannedLabel_->setText(QString::number(plan_.plannedUah) + QStringLiteral(" ₴"));
    remainingLabel_->setText(QString::number(plan_.remainingUah) + QStringLiteral(" ₴"));
    const std::int64_t scaled = plan_.limitUah > 0
        ? (static_cast<std::int64_t>(plan_.plannedUah) * 100) / plan_.limitUah
        : (plan_.plannedUah == 0 ? 0 : 100);
    usageBar_->setValue(static_cast<int>(std::clamp<std::int64_t>(scaled, 0, 100)));
    if (plan_.withinBudget) {
        statusLabel_->setText(QStringLiteral("В пределах лимита. Можно менять категории без потери текущего распределения."));
        statusLabel_->setStyleSheet(QStringLiteral("color:#7FD6A3;font-weight:600;"));
    } else {
        statusLabel_->setText(QStringLiteral("Превышение бюджета: ") + QString::number(-plan_.remainingUah) + QStringLiteral(" ₴. Перераспредели суммы или увеличь лимит."));
        statusLabel_->setStyleSheet(QStringLiteral("color:#FF9A86;font-weight:700;"));
    }
}
