#include "query/query_parser.h"

#include <exception>
#include <fstream>
#include <sstream>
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
      return Status::Error(ErrorCode::ParseError,
                           "Invalid floating-point value: " + input);
    }
    return value;
  } catch (const std::exception&) {
    return Status::Error(ErrorCode::ParseError,
                         "Invalid floating-point value: " + input);
  }
}

StatusOr<std::unordered_map<std::string, std::string>> ParseTokens(const std::string& line) {
  std::unordered_map<std::string, std::string> values;
  std::istringstream iss(line);
  std::string token;

  // 查询语法采用 token 形式：每个 token 必须是 key=value。
  // 这样可保证解析过程确定且按行处理，便于批量执行。
  while (iss >> token) {
    std::size_t pos = token.find('=');
    if (pos == std::string::npos || pos == 0 || pos == token.size() - 1) {
      return Status::Error(ErrorCode::ParseError,
                           "Invalid token, expected key=value: " + token);
    }

    std::string key = ToLowerAscii(Trim(token.substr(0, pos)));
    std::string value = Trim(token.substr(pos + 1));

    if (key.empty() || value.empty()) {
      return Status::Error(ErrorCode::ParseError,
                           "Empty key or value in token: " + token);
    }

    if (values.find(key) != values.end()) {
      return Status::Error(ErrorCode::ParseError,
                           "Duplicate key in query line: " + key);
    }

    values[key] = value;
  }

  return values;
}

StatusOr<std::vector<FilterPredicate>> ParseWhere(const std::string& where_clause) {
  std::vector<FilterPredicate> filters;
  if (where_clause.empty()) {
    return filters;
  }

  // where 子句格式：col1:val1,col2:val2
  for (const std::string& pair_text : Split(where_clause, ',', false)) {
    std::size_t pos = pair_text.find(':');
    if (pos == std::string::npos || pos == 0 || pos == pair_text.size() - 1) {
      return Status::Error(ErrorCode::ParseError,
                           "Invalid where predicate, expected column:value: " +
                               pair_text);
    }

    FilterPredicate predicate;
    predicate.column = Trim(pair_text.substr(0, pos));
    predicate.value = Trim(pair_text.substr(pos + 1));

    if (predicate.column.empty() || predicate.value.empty()) {
      return Status::Error(ErrorCode::ParseError,
                           "Invalid empty where predicate: " + pair_text);
    }

    filters.push_back(std::move(predicate));
  }

  return filters;
}

StatusOr<std::pair<double, double>> ParseClip(const std::string& clip_text) {
  std::size_t pos = clip_text.find(':');
  if (pos == std::string::npos || pos == 0 || pos == clip_text.size() - 1) {
    return Status::Error(ErrorCode::ParseError,
                         "Invalid clip expression, expected min:max");
  }

  auto min_or = ParseDoubleStrict(Trim(clip_text.substr(0, pos)));
  if (!min_or.ok()) {
    return min_or.status();
  }

  auto max_or = ParseDoubleStrict(Trim(clip_text.substr(pos + 1)));
  if (!max_or.ok()) {
    return max_or.status();
  }

  if (min_or.value() >= max_or.value()) {
    return Status::Error(ErrorCode::InvalidQueryParameters,
                         "Clip range must satisfy min < max");
  }

  return std::make_pair(min_or.value(), max_or.value());
}

}  // 匿名命名空间

StatusOr<std::vector<ParsedQueryLine>> QueryParser::ParseFile(const std::string& path) {
  std::ifstream file(path);
  if (!file.is_open()) {
    return Status::Error(ErrorCode::FileError,
                         "Failed to open query script file: " + path);
  }

  std::vector<ParsedQueryLine> parsed;
  std::string line;
  std::size_t line_no = 0;

  while (std::getline(file, line)) {
    ++line_no;
    std::string trimmed = Trim(line);
    if (trimmed.empty() || trimmed[0] == '#') {
      continue;
    }

    // 解析错误按行记录，而不是整份脚本直接中止。
    // 这支持“尽力而为”的批处理执行模式。
    parsed.push_back(ParseLine(trimmed, line_no));
  }

  return parsed;
}

ParsedQueryLine QueryParser::ParseLine(const std::string& raw_line, std::size_t line_no) {
  ParsedQueryLine line_result;
  line_result.line_no = line_no;
  line_result.raw_line = raw_line;

  auto kv_or = ParseTokens(raw_line);
  if (!kv_or.ok()) {
    line_result.status = kv_or.status();
    return line_result;
  }

  const auto& kv = kv_or.value();

  auto required = [&](const std::string& key) -> StatusOr<std::string> {
    auto it = kv.find(key);
    if (it == kv.end()) {
      return Status::Error(ErrorCode::ParseError, "Missing required key: " + key);
    }
    return it->second;
  };

  auto type_or = required("type");
  if (!type_or.ok()) {
    line_result.status = type_or.status();
    return line_result;
  }

  auto epsilon_or = required("epsilon");
  if (!epsilon_or.ok()) {
    line_result.status = epsilon_or.status();
    return line_result;
  }

  auto column_or = required("column");
  if (!column_or.ok()) {
    line_result.status = column_or.status();
    return line_result;
  }

  auto epsilon_value_or = ParseDoubleStrict(epsilon_or.value());
  if (!epsilon_value_or.ok()) {
    line_result.status = epsilon_value_or.status();
    return line_result;
  }

  if (epsilon_value_or.value() <= 0.0) {
    line_result.status =
        Status::Error(ErrorCode::InvalidQueryParameters, "epsilon must be > 0");
    return line_result;
  }

  QuerySpec spec;
  spec.line_no = line_no;
  spec.epsilon = epsilon_value_or.value();

  auto where_it = kv.find("where");
  auto filters_or = ParseWhere(where_it == kv.end() ? "" : where_it->second);
  if (!filters_or.ok()) {
    line_result.status = filters_or.status();
    return line_result;
  }
  spec.filters = std::move(filters_or.value());

  std::string type_text = ToLowerAscii(type_or.value());
  if (type_text == "mean" || type_text == "mean_numeric") {
    auto clip_or = required("clip");
    if (!clip_or.ok()) {
      line_result.status = clip_or.status();
      return line_result;
    }

    auto clip_pair_or = ParseClip(clip_or.value());
    if (!clip_pair_or.ok()) {
      line_result.status = clip_pair_or.status();
      return line_result;
    }

    MeanQueryPayload payload;
    payload.column = column_or.value();
    payload.clip_min = clip_pair_or.value().first;
    payload.clip_max = clip_pair_or.value().second;

    spec.type = QueryType::Mean;
    spec.payload = std::move(payload);

  } else if (type_text == "mode" || type_text == "mode_categorical") {
    auto candidates_or = required("candidates");
    if (!candidates_or.ok()) {
      line_result.status = candidates_or.status();
      return line_result;
    }

    std::vector<std::string> candidates = Split(candidates_or.value(), '|', false);
    if (candidates.empty()) {
      line_result.status = Status::Error(ErrorCode::InvalidQueryParameters,
                                         "mode query requires candidates");
      return line_result;
    }

    ModeQueryPayload payload;
    payload.column = column_or.value();
    payload.candidates = std::move(candidates);

    spec.type = QueryType::Mode;
    spec.payload = std::move(payload);
  } else {
    line_result.status =
        Status::Error(ErrorCode::ParseError, "Unsupported query type: " + type_text);
    return line_result;
  }

  line_result.spec = spec;
  line_result.status = Status::Ok();
  return line_result;
}

}  // 命名空间 dp
