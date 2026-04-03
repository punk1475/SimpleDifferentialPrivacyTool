#include <random>
#include <string>
#include <vector>

#include "dp/exponential_mechanism.h"
#include "dp/laplace_mechanism.h"
#include "test_utils.h"

int main() {
  using namespace dp;

  std::mt19937_64 rng1(42);
  std::mt19937_64 rng2(42);

  auto lap1 = LaplaceMechanism::Release(10.0, 2.0, 0.5, rng1);
  auto lap2 = LaplaceMechanism::Release(10.0, 2.0, 0.5, rng2);

  EXPECT_TRUE(lap1.ok());
  EXPECT_TRUE(lap2.ok());
  EXPECT_NEAR(lap1.value().scale, 4.0, 1e-12);
  EXPECT_NEAR(lap1.value().noisy_value, lap2.value().noisy_value, 1e-12);

  std::vector<std::string> candidates{"A", "B", "C"};
  std::vector<double> utilities{10.0, 1.0, 1.0};

  std::mt19937_64 rng3(123);
  std::mt19937_64 rng4(123);

  auto exp1 = ExponentialMechanism::Select(candidates, utilities, 1.0, 1.0, rng3);
  auto exp2 = ExponentialMechanism::Select(candidates, utilities, 1.0, 1.0, rng4);

  EXPECT_TRUE(exp1.ok());
  EXPECT_TRUE(exp2.ok());
  EXPECT_EQ(exp1.value().selected, exp2.value().selected);

  double prob_sum = 0.0;
  for (double p : exp1.value().probabilities) {
    prob_sum += p;
  }
  EXPECT_NEAR(prob_sum, 1.0, 1e-12);

  auto invalid = ExponentialMechanism::Select(candidates, utilities, 1.0, 0.0, rng3);
  EXPECT_TRUE(!invalid.ok());

  return 0;
}
