#include "cli/engine.h"

#include <iomanip>
#include <optional>
#include <random>
#include <sstream>

#include "common/string_utils.h"
#include "data/csv_loader.h"
#include "dp/exponential_mechanism.h"
#include "dp/laplace_mechanism.h"
#include "query/query_evaluator.h"
#include "query/query_parser.h"
#include "security/budget_accountant.h"

namespace dp {
namespace {

std::string QueryTypeName(QueryType type) {
  switch (type) {
    case QueryType::Mean:
      return "mean";
    case QueryType::Mode:
      return "mode";
  }
  return "unknown";
}

std::string FormatDouble(double value) {
  std::ostringstream oss;
  oss << std::setprecision(12) << value;
  return oss.str();
}

std::string BuildBudgetJson(const BudgetAccountant& budget) {
  std::ostringstream oss;
  oss << "\"budget\":{"
      << "\"total\":" << FormatDouble(budget.total()) << ","
      << "\"spent\":" << FormatDouble(budget.spent()) << ","
      << "\"remaining\":" << FormatDouble(budget.remaining()) << "}";
  return oss.str();
}

std::string BuildErrorJson(std::size_t line_no, const std::string& query_type,
                           const Status& status, double epsilon_requested,
                           double epsilon_consumed,
                           const BudgetAccountant& budget) {
  std::ostringstream oss;
  oss << "{";
  oss << "\"line\":" << line_no << ",";
  oss << "\"status\":\"error\",";
  oss << "\"query_type\":\"" << EscapeJsonString(query_type) << "\",";
  oss << "\"error_code\":\"" << ErrorCodeName(status.code) << "\",";
  oss << "\"message\":\"" << EscapeJsonString(status.message) << "\",";
  oss << "\"epsilon_requested\":" << FormatDouble(epsilon_requested) << ",";
  oss << "\"epsilon_consumed\":" << FormatDouble(epsilon_consumed) << ",";
  oss << BuildBudgetJson(budget);
  oss << "}";
  return oss.str();
}

std::string BuildMeanSuccessJson(std::size_t line_no, double epsilon,
                                 const LaplaceReleaseResult& release,
                                 const BudgetAccountant& budget) {
  std::ostringstream oss;
  oss << "{";
  oss << "\"line\":" << line_no << ",";
  oss << "\"status\":\"ok\",";
  oss << "\"query_type\":\"mean\",";
  oss << "\"epsilon_requested\":" << FormatDouble(epsilon) << ",";
  oss << "\"epsilon_consumed\":" << FormatDouble(epsilon) << ",";
  oss << "\"result\":{";
  oss << "\"value\":" << FormatDouble(release.noisy_value);
  oss << "},";
  oss << "\"privacy\":{";
  oss << "\"mechanism\":\"laplace\",";
  oss << "\"epsilon\":" << FormatDouble(epsilon) << ",";
  oss << "\"sensitivity\":" << FormatDouble(release.sensitivity) << ",";
  oss << "\"scale\":" << FormatDouble(release.scale);
  oss << "},";
  oss << BuildBudgetJson(budget);
  oss << "}";
  return oss.str();
}

std::string BuildModeSuccessJson(std::size_t line_no, double epsilon,
                                 const ExponentialReleaseResult& release,
                                 const BudgetAccountant& budget) {
  std::ostringstream oss;
  oss << "{";
  oss << "\"line\":" << line_no << ",";
  oss << "\"status\":\"ok\",";
  oss << "\"query_type\":\"mode\",";
  oss << "\"epsilon_requested\":" << FormatDouble(epsilon) << ",";
  oss << "\"epsilon_consumed\":" << FormatDouble(epsilon) << ",";
  oss << "\"result\":{";
  oss << "\"value\":\"" << EscapeJsonString(release.selected) << "\"";
  oss << "},";
  oss << "\"privacy\":{";
  oss << "\"mechanism\":\"exponential\",";
  oss << "\"epsilon\":" << FormatDouble(epsilon) << ",";
  oss << "\"sensitivity\":" << FormatDouble(release.sensitivity) << ",";
  oss << "\"scale\":null";
  oss << "},";
  oss << BuildBudgetJson(budget);
  oss << "}";
  return oss.str();
}

}  // 匿名命名空间

int Engine::Run(const CliOptions& options, std::ostream& out, std::ostream& err) const {
  if (options.epsilon_total <= 0.0) {
    err << "epsilon-total must be > 0\n";
    return 2;
  }

  CsvLoadOptions load_options;
  if (!options.alias_path.empty()) {
    auto aliases_or = CsvLoader::LoadHeaderAliases(options.alias_path);
    if (!aliases_or.ok()) {
      err << aliases_or.status().message << "\n";
      return 2;
    }
    load_options.header_aliases = std::move(aliases_or.value());
  }

  auto table_or = CsvLoader::Load(options.csv_path, load_options);
  if (!table_or.ok()) {
    err << table_or.status().message << "\n";
    return 2;
  }

  auto parsed_or = QueryParser::ParseFile(options.queries_path);
  if (!parsed_or.ok()) {
    err << parsed_or.status().message << "\n";
    return 2;
  }

  const DataTable& table = table_or.value();
  const auto& parsed_lines = parsed_or.value();

  BudgetAccountant budget(options.epsilon_total);
  std::mt19937_64 rng(options.seed);

  for (const auto& parsed : parsed_lines) {
    // 解析失败仅影响当前行；批处理继续执行后续查询。
    if (!parsed.status.ok()) {
      out << BuildErrorJson(parsed.line_no, "unknown", parsed.status, 0.0, 0.0, budget)
          << "\n";
      continue;
    }

    if (!parsed.spec.has_value()) {
      Status status = Status::Error(ErrorCode::InternalError,
                                    "Parser returned ok status but no QuerySpec");
      out << BuildErrorJson(parsed.line_no, "unknown", status, 0.0, 0.0, budget) << "\n";
      continue;
    }

    const QuerySpec& spec = parsed.spec.value();
    const std::string query_type = QueryTypeName(spec.type);

    // 先消耗预算（顺序组合记账），再执行查询。
    if (!budget.TryConsume(spec.epsilon)) {
      Status status =
          Status::Error(ErrorCode::BudgetExceeded, "Budget exceeded; query refused");
      out << BuildErrorJson(spec.line_no, query_type, status, spec.epsilon, 0.0, budget)
          << "\n";
      continue;
    }

    if (spec.type == QueryType::Mean) {
      const auto* payload = std::get_if<MeanQueryPayload>(&spec.payload);
      if (payload == nullptr) {
        Status status = Status::Error(
            ErrorCode::InternalError,
            "Query payload mismatch: expected MeanQueryPayload");
        out << BuildErrorJson(spec.line_no, query_type, status, spec.epsilon,
                              spec.epsilon, budget)
            << "\n";
        continue;
      }

      auto eval_or = QueryEvaluator::EvaluateMean(table, *payload, spec.filters);
      if (!eval_or.ok()) {
        out << BuildErrorJson(spec.line_no, query_type, eval_or.status(), spec.epsilon,
                              spec.epsilon, budget)
            << "\n";
        continue;
      }

      auto release_or = LaplaceMechanism::Release(eval_or.value().mean,
                                                  eval_or.value().sensitivity,
                                                  spec.epsilon, rng);
      if (!release_or.ok()) {
        out << BuildErrorJson(spec.line_no, query_type, release_or.status(),
                              spec.epsilon, spec.epsilon, budget)
            << "\n";
        continue;
      }

      out << BuildMeanSuccessJson(spec.line_no, spec.epsilon, release_or.value(), budget)
          << "\n";
      continue;
    }

    const auto* payload = std::get_if<ModeQueryPayload>(&spec.payload);
    if (payload == nullptr) {
      Status status =
          Status::Error(ErrorCode::InternalError,
                        "Query payload mismatch: expected ModeQueryPayload");
      out << BuildErrorJson(spec.line_no, query_type, status, spec.epsilon, spec.epsilon,
                            budget)
          << "\n";
      continue;
    }

    auto eval_or = QueryEvaluator::EvaluateMode(table, *payload, spec.filters);
    if (!eval_or.ok()) {
      out << BuildErrorJson(spec.line_no, query_type, eval_or.status(), spec.epsilon,
                            spec.epsilon, budget)
          << "\n";
      continue;
    }

    constexpr double kUtilitySensitivity = 1.0;
    auto release_or = ExponentialMechanism::Select(eval_or.value().candidates,
                                                   eval_or.value().utilities,
                                                   kUtilitySensitivity,
                                                   spec.epsilon, rng);
    if (!release_or.ok()) {
      out << BuildErrorJson(spec.line_no, query_type, release_or.status(), spec.epsilon,
                            spec.epsilon, budget)
          << "\n";
      continue;
    }

    out << BuildModeSuccessJson(spec.line_no, spec.epsilon, release_or.value(), budget)
        << "\n";
  }

  return 0;
}

}  // 命名空间 dp
