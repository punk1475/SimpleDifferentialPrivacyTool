#pragma once

#include <random>

#include "common/errors.h"
#include "common/types.h"

namespace dp {

class LaplaceMechanism {
 public:
  static StatusOr<LaplaceReleaseResult> Release(double value, double sensitivity,
                                                double epsilon,
                                                std::mt19937_64& rng);
};

}  // 命名空间 dp
