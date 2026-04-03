#include "security/budget_accountant.h"
#include "test_utils.h"

int main() {
  using namespace dp;

  BudgetAccountant accountant(1.0);

  EXPECT_TRUE(accountant.TryConsume(0.3));
  EXPECT_NEAR(accountant.spent(), 0.3, 1e-12);
  EXPECT_NEAR(accountant.remaining(), 0.7, 1e-12);

  EXPECT_TRUE(accountant.TryConsume(0.7));
  EXPECT_NEAR(accountant.spent(), 1.0, 1e-12);
  EXPECT_NEAR(accountant.remaining(), 0.0, 1e-12);

  EXPECT_TRUE(!accountant.TryConsume(0.01));
  EXPECT_NEAR(accountant.spent(), 1.0, 1e-12);

  EXPECT_TRUE(!accountant.TryConsume(0.0));
  EXPECT_TRUE(!accountant.TryConsume(-0.1));

  return 0;
}
