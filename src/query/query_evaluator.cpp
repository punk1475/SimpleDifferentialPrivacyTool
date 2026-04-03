#include "query/query_evaluator.h"

#include <algorithm>
#include <cmath>
#include <exception>
#include <unordered_map>
#include <utility>

#include "common/string_utils.h"

namespace dp {
namespace {

StatusOr<double> ParseDoubleStrict(const std::string& input) {
  try {
    std::size_t processed = 0;
    double value = std::stod(input, &processed);
    if (processed != input.size()) {
      return Status::Error(ErrorCode::InvalidNumericValue,
                           "Invalid numeric value: " + input);
    }
    return value;
  } catch (const std::exception&) {
    return Status::Error(ErrorCode::InvalidNumericValue,
                         "Invalid numeric value: " + input);
  }
}

bool MatchesFilters(const std::vector<std::string>& row,
                    const std::vector<std::pair<std::size_t, std::string>>& resolved_filters) {
  // 仅支持相等过滤，设计上保持简单且易审计。
  for (const auto& item : resolved_filters) {
    const std::size_t idx = item.first;
    const std::string& expected = item.second;
    if (idx >= row.size() || row[idx] != expected) {
      return false;
    }
  }
  return true;
}

}  // 匿名命名空间

StatusOr<std::size_t> QueryEvaluator::ResolveColumnIndex(const DataTable& table,
                                                         const std::string& column_name) {
  std::string canonical = CanonicalizeName(column_name);
  auto it = table.canonical_col_index.find(canonical);
  if (it == table.canonical_col_index.end()) {
    return Status::Error(ErrorCode::ColumnNotFound,
                         "Column not found: " + column_name +
                             " (canonical: " + canonical + ")");
  }
  return it->second;
}

StatusOr<std::vector<std::pair<std::size_t, std::string>>> QueryEvaluator::ResolveFilters(
    const DataTable& table, const std::vector<FilterPredicate>& filters) {
  std::vector<std::pair<std::size_t, std::string>> resolved;
  resolved.reserve(filters.size());

  for (const auto& filter : filters) {
    auto idx_or = ResolveColumnIndex(table, filter.column);
    if (!idx_or.ok()) {
      return idx_or.status();
    }
    resolved.emplace_back(idx_or.value(), filter.value);
  }

  return resolved;
}

StatusOr<MeanEvalResult> QueryEvaluator::EvaluateMean(
    const DataTable& table, const MeanQueryPayload& payload,
    const std::vector<FilterPredicate>& filters) {
  if (payload.clip_min >= payload.clip_max) {
    return Status::Error(ErrorCode::InvalidQueryParameters,
                         "Mean query clip range must satisfy min < max");
  }

  auto target_idx_or = ResolveColumnIndex(table, payload.column);
  if (!target_idx_or.ok()) {
    return target_idx_or.status();
  }

  auto resolved_filters_or = ResolveFilters(table, filters);
  if (!resolved_filters_or.ok()) {
    return resolved_filters_or.status();
  }

  const std::size_t target_idx = target_idx_or.value();
  const auto& resolved_filters = resolved_filters_or.value();

  double sum = 0.0;
  std::size_t matched_rows = 0;
  std::size_t numeric_rows = 0;

  for (const auto& row : table.rows) {
    if (!MatchesFilters(row, resolved_filters)) {
      continue;
    }
    ++matched_rows;

    if (target_idx >= row.size()) {
      return Status::Error(ErrorCode::InternalError,
                           "Target column index out of range while evaluating mean");
    }

    const std::string& raw_value = row[target_idx];
    if (IsMissingValue(raw_value)) {
      continue;
    }

    auto value_or = ParseDoubleStrict(raw_value);
    if (!value_or.ok()) {
      return value_or.status();
    }

    double value = value_or.value();
    // 强制截断用于约束每条记录的贡献，并显式体现保守敏感度记账。
    value = std::max(payload.clip_min, std::min(payload.clip_max, value));

    sum += value;
    ++numeric_rows;
  }

  if (matched_rows == 0 || numeric_rows == 0) {
    return Status::Error(ErrorCode::EmptySubset,
                         "Filtered subset has no usable numeric rows");
  }

  MeanEvalResult result;
  result.mean = sum / static_cast<double>(numeric_rows);
  // 在本项目设计下，对外发布均值采用保守的全局敏感度。
  result.sensitivity = payload.clip_max - payload.clip_min;
  result.matched_rows = matched_rows;
  result.numeric_rows = numeric_rows;

  return result;
}

StatusOr<ModeEvalResult> QueryEvaluator::EvaluateMode(
    const DataTable& table, const ModeQueryPayload& payload,
    const std::vector<FilterPredicate>& filters) {
  if (payload.candidates.empty()) {
    return Status::Error(ErrorCode::InvalidQueryParameters,
                         "Mode query must include at least one candidate");
  }

  auto target_idx_or = ResolveColumnIndex(table, payload.column);
  if (!target_idx_or.ok()) {
    return target_idx_or.status();
  }

  auto resolved_filters_or = ResolveFilters(table, filters);
  if (!resolved_filters_or.ok()) {
    return resolved_filters_or.status();
  }

  const std::size_t target_idx = target_idx_or.value();
  const auto& resolved_filters = resolved_filters_or.value();

  std::unordered_map<std::string, double> counts;
  for (const auto& candidate : payload.candidates) {
    counts[candidate] = 0.0;
  }

  std::size_t matched_rows = 0;
  for (const auto& row : table.rows) {
    if (!MatchesFilters(row, resolved_filters)) {
      continue;
    }
    ++matched_rows;

    if (target_idx >= row.size()) {
      return Status::Error(ErrorCode::InternalError,
                           "Target column index out of range while evaluating mode");
    }

    const std::string& value = row[target_idx];
    if (IsMissingValue(value)) {
      continue;
    }

    // 仅对公开候选项计分；未出现在候选集中的值会被忽略。
    auto it = counts.find(value);
    if (it != counts.end()) {
      it->second += 1.0;
    }
  }

  if (matched_rows == 0) {
    return Status::Error(ErrorCode::EmptySubset,
                         "Filtered subset is empty for mode query");
  }

  ModeEvalResult result;
  result.candidates = payload.candidates;
  result.utilities.reserve(payload.candidates.size());
  result.matched_rows = matched_rows;

  for (const auto& candidate : payload.candidates) {
    result.utilities.push_back(counts[candidate]);
  }

  return result;
}

}  // 命名空间 dp
