#pragma once

#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <unordered_map>
#include <variant>
#include <vector>

#include "common/errors.h"

namespace dp {

enum class QueryType {
  Mean,
  Mode
};

struct FilterPredicate {
  std::string column;
  std::string value;
};

struct MeanQueryPayload {
  std::string column;
  double clip_min = 0.0;
  double clip_max = 0.0;
};

struct ModeQueryPayload {
  std::string column;
  std::vector<std::string> candidates;
};

using QueryPayload = std::variant<MeanQueryPayload, ModeQueryPayload>;

struct QuerySpec {
  std::size_t line_no = 0;
  QueryType type = QueryType::Mean;
  double epsilon = 0.0;
  std::vector<FilterPredicate> filters;
  QueryPayload payload = MeanQueryPayload{};
};

struct ParsedQueryLine {
  std::size_t line_no = 0;
  std::string raw_line;
  Status status = Status::Ok();
  std::optional<QuerySpec> spec;
};

struct DataTable {
  std::vector<std::string> original_headers;
  std::vector<std::string> canonical_headers;
  std::unordered_map<std::string, std::size_t> canonical_col_index;
  std::vector<std::vector<std::string>> rows;
};

struct MeanEvalResult {
  double mean = 0.0;
  double sensitivity = 0.0;
  std::size_t matched_rows = 0;
  std::size_t numeric_rows = 0;
};

struct ModeEvalResult {
  std::vector<std::string> candidates;
  std::vector<double> utilities;
  std::size_t matched_rows = 0;
};

struct LaplaceReleaseResult {
  double noisy_value = 0.0;
  double scale = 0.0;
  double sensitivity = 0.0;
};

struct ExponentialReleaseResult {
  std::string selected;
  double sensitivity = 0.0;
  std::vector<double> probabilities;
};

struct CliOptions {
  std::string csv_path;
  std::string queries_path;
  std::string alias_path;
  double epsilon_total = 0.0;
  std::uint64_t seed = 0;
};

}  // 命名空间 dp
