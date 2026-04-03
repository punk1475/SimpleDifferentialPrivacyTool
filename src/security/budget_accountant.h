#pragma once

namespace dp {

class BudgetAccountant {
 public:
  explicit BudgetAccountant(double total_epsilon, double tolerance = 1e-12);

  bool TryConsume(double epsilon_request);

  double total() const;
  double spent() const;
  double remaining() const;

 private:
  double total_epsilon_;
  double spent_epsilon_;
  double tolerance_;
};

}  // 命名空间 dp
