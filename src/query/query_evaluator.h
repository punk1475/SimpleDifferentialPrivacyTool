#pragma once

#include <unordered_map>
#include <vector>

#include "common/errors.h"
#include "common/types.h"

namespace dp {

class QueryEvaluator {
 public:
  static StatusOr<MeanEvalResult> EvaluateMean(const DataTable& table,
                                               const MeanQueryPayload& payload,
                                               const std::vector<FilterPredicate>& filters);

  static StatusOr<ModeEvalResult> EvaluateMode(const DataTable& table,
                                               const ModeQueryPayload& payload,
                                               const std::vector<FilterPredicate>& filters);

 private:
  static StatusOr<std::size_t> ResolveColumnIndex(const DataTable& table,
                                                  const std::string& column_name);

  static StatusOr<std::vector<std::pair<std::size_t, std::string>>> ResolveFilters(
      const DataTable& table, const std::vector<FilterPredicate>& filters);
};

}  // 命名空间 dp
