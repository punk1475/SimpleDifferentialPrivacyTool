#include "dp/laplace_mechanism.h"

#include <cmath>
#include <limits>

namespace dp {

StatusOr<LaplaceReleaseResult> LaplaceMechanism::Release(double value, double sensitivity,
                                                         double epsilon,
                                                         std::mt19937_64& rng) {
  if (epsilon <= 0.0) {
    return Status::Error(ErrorCode::InvalidQueryParameters,
                         "Laplace epsilon must be > 0");
  }
  if (sensitivity < 0.0) {
    return Status::Error(ErrorCode::InvalidQueryParameters,
                         "Laplace sensitivity must be >= 0");
  }

  LaplaceReleaseResult result;
  result.sensitivity = sensitivity;
  // 拉普拉斯分布尺度参数 b = Delta_f / epsilon。
  result.scale = (sensitivity == 0.0) ? 0.0 : (sensitivity / epsilon);

  if (result.scale == 0.0) {
    result.noisy_value = value;
    return result;
  }

  std::uniform_real_distribution<double> uniform(-0.5, 0.5);
  double u = uniform(rng);

  const double max_u = 0.5 - std::numeric_limits<double>::epsilon();
  if (u >= max_u) {
    u = max_u;
  }
  if (u <= -max_u) {
    u = -max_u;
  }

  // 使用逆 CDF 对 Laplace(0, b) 采样：
  // noise = -b * sign(u) * ln(1 - 2|u|)，其中 u ~ U(-0.5, 0.5)
  const double sign = (u < 0.0) ? -1.0 : 1.0;
  const double noise = -result.scale * sign * std::log(1.0 - 2.0 * std::abs(u));

  result.noisy_value = value + noise;
  return result;
}

}  // 命名空间 dp
