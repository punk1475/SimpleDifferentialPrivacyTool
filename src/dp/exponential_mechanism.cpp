#include "dp/exponential_mechanism.h"

#include <algorithm>
#include <cmath>
#include <numeric>
#include <random>

namespace dp {

StatusOr<ExponentialReleaseResult> ExponentialMechanism::Select(
    const std::vector<std::string>& candidates,
    const std::vector<double>& utilities,
    double sensitivity,
    double epsilon,
    std::mt19937_64& rng) {
  if (candidates.empty()) {
    return Status::Error(ErrorCode::InvalidQueryParameters,
                         "Exponential mechanism requires non-empty candidates");
  }
  if (candidates.size() != utilities.size()) {
    return Status::Error(ErrorCode::InvalidQueryParameters,
                         "Candidates and utilities size mismatch");
  }
  if (epsilon <= 0.0) {
    return Status::Error(ErrorCode::InvalidQueryParameters,
                         "Exponential epsilon must be > 0");
  }
  if (sensitivity <= 0.0) {
    return Status::Error(ErrorCode::InvalidQueryParameters,
                         "Exponential sensitivity must be > 0");
  }

  // 先做最大值平移可提升 utilities 较大时 exp() 的数值稳定性。
  const double max_utility = *std::max_element(utilities.begin(), utilities.end());

  std::vector<double> weights;
  weights.reserve(utilities.size());

  for (double utility : utilities) {
    // 指数机制打分：
    // p(r) 与 exp(epsilon * u(D,r) / (2 * Delta_u)) 成正比。
    const double exponent = (epsilon * (utility - max_utility)) / (2.0 * sensitivity);
    weights.push_back(std::exp(exponent));
  }

  const double sum_weights = std::accumulate(weights.begin(), weights.end(), 0.0);
  if (sum_weights <= 0.0 || !std::isfinite(sum_weights)) {
    return Status::Error(ErrorCode::InternalError,
                         "Invalid weight sum in exponential mechanism");
  }

  std::vector<double> probabilities;
  probabilities.reserve(weights.size());
  for (double weight : weights) {
    probabilities.push_back(weight / sum_weights);
  }

  // 仅采样并输出一个类别标签，不暴露原始打分向量。
  std::discrete_distribution<std::size_t> dist(weights.begin(), weights.end());
  const std::size_t selected_idx = dist(rng);

  ExponentialReleaseResult result;
  result.selected = candidates[selected_idx];
  result.sensitivity = sensitivity;
  result.probabilities = std::move(probabilities);

  return result;
}

}  // 命名空间 dp
