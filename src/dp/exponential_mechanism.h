#pragma once

#include <random>
#include <string>
#include <vector>

#include "common/errors.h"
#include "common/types.h"

namespace dp {

class ExponentialMechanism {
 public:
  static StatusOr<ExponentialReleaseResult> Select(
      const std::vector<std::string>& candidates,
      const std::vector<double>& utilities,
      double sensitivity,
      double epsilon,
      std::mt19937_64& rng);
};

}  // 命名空间 dp
