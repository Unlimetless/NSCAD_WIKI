// NSCAD 2D CAD Kernel - cumulative topology work budget.
// One work unit is one closed edge-pair test, one ray/edge winding test,
// or one arrangement node insertion or edge split. A public topology call
// installs one budget; nested boolean calls share it.
#pragma once

#include "nscad/limits.hpp"
#include <cstddef>

namespace nscad::kernel::detail {

struct WorkBudget {
    std::size_t used = 0;
    std::size_t cap = policy::MAX_TOPOLOGY_WORK;
    bool exceeded = false;

    [[nodiscard]] bool add(std::size_t n = 1) noexcept {
        if (exceeded) {
            return false;
        }
        if (n > cap || used > cap - n) {
            exceeded = true;
            used = cap;
            return false;
        }
        used += n;
        return true;
    }
};

inline WorkBudget*& budget_slot() noexcept {
    thread_local WorkBudget* slot = nullptr;
    return slot;
}

[[nodiscard]] inline WorkBudget* current_budget() noexcept {
    return budget_slot();
}

[[nodiscard]] inline bool charge_work(std::size_t n = 1) noexcept {
    WorkBudget* budget = current_budget();
    if (budget == nullptr) {
        return true;
    }
    return budget->add(n);
}

[[nodiscard]] inline bool budget_exceeded() noexcept {
    const WorkBudget* budget = current_budget();
    return budget != nullptr && budget->exceeded;
}

struct BudgetScope {
    WorkBudget* prev;
    explicit BudgetScope(WorkBudget& budget) noexcept : prev(budget_slot()) {
        budget_slot() = &budget;
    }
    ~BudgetScope() { budget_slot() = prev; }
    BudgetScope(const BudgetScope&) = delete;
    BudgetScope& operator=(const BudgetScope&) = delete;
};

}  // namespace nscad::kernel::detail
