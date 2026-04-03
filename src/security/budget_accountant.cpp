#include "security/budget_accountant.h"

#include <algorithm>

namespace dp {

BudgetAccountant::BudgetAccountant(double total_epsilon, double tolerance)
    : total_epsilon_(std::max(0.0, total_epsilon)),
      spent_epsilon_(0.0),
      tolerance_(std::max(0.0, tolerance)) {}

bool BudgetAccountant::TryConsume(double epsilon_request) {
  if (epsilon_request <= 0.0) {
    return false;
  }

  // 顺序组合：仅当累计 epsilon 不超过总预算时才批准本次消耗。
  if (spent_epsilon_ + epsilon_request <= total_epsilon_ + tolerance_) {
    spent_epsilon_ += epsilon_request;
    return true;
  }

  return false;
}

double BudgetAccountant::total() const { return total_epsilon_; }

double BudgetAccountant::spent() const { return spent_epsilon_; }

double BudgetAccountant::remaining() const {
  const double rem = total_epsilon_ - spent_epsilon_;
  return rem < 0.0 ? 0.0 : rem;
}

}  // 命名空间 dp
