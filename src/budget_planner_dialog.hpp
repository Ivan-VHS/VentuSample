#pragma once

class QWidget;

namespace ventu {

// Opens the local, in-memory budget planner. No account or network access is used.
void showBudgetPlanner(QWidget* parent = nullptr);

} // namespace ventu
