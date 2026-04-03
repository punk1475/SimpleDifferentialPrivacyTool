#include "data/csv_loader.h"

#include <fstream>
#include <sstream>
#include <utility>

#include "common/string_utils.h"

namespace dp {

StatusOr<std::vector<std::string>> CsvLoader::ParseCsvLine(const std::string& line) {
  std::vector<std::string> cells;
  std::string current;
  bool in_quotes = false;

  // 最小化 RFC4180 风格解析器：
  // - 支持带引号字段
  // - 支持引号内的转义双引号 ""
  // - 仅在引号外按逗号分列
  for (std::size_t i = 0; i < line.size(); ++i) {
    char ch = line[i];

    if (in_quotes) {
      if (ch == '"') {
        if (i + 1 < line.size() && line[i + 1] == '"') {
          current.push_back('"');
          ++i;
        } else {
          in_quotes = false;
        }
      } else {
        current.push_back(ch);
      }
      continue;
    }

    if (ch == ',') {
      cells.push_back(Trim(current));
      current.clear();
    } else if (ch == '"') {
      in_quotes = true;
    } else {
      current.push_back(ch);
    }
  }

  if (in_quotes) {
    return Status::Error(ErrorCode::ParseError, "Unclosed quoted field in CSV line");
  }

  cells.push_back(Trim(current));
  return cells;
}

StatusOr<HeaderAliasMap> CsvLoader::LoadHeaderAliases(const std::string& path) {
  std::ifstream file(path);
  if (!file.is_open()) {
    return Status::Error(ErrorCode::FileError, "Failed to open alias file: " + path);
  }

  HeaderAliasMap aliases;
  std::string line;
  std::size_t line_no = 0;
  while (std::getline(file, line)) {
    ++line_no;
    std::string trimmed = Trim(line);
    if (trimmed.empty() || trimmed[0] == '#') {
      continue;
    }

    std::size_t eq_pos = trimmed.find('=');
    if (eq_pos == std::string::npos) {
      return Status::Error(ErrorCode::ParseError,
                           "Invalid alias line " + std::to_string(line_no) +
                               ": expected source=target");
    }

    std::string source = CanonicalizeName(trimmed.substr(0, eq_pos));
    std::string target = CanonicalizeName(trimmed.substr(eq_pos + 1));

    if (source.empty() || target.empty()) {
      return Status::Error(ErrorCode::ParseError,
                           "Invalid alias line " + std::to_string(line_no) +
                               ": source/target cannot be empty");
    }

    // 别名文件中若键重复，后出现的配置覆盖先前配置。
    aliases[source] = target;
  }

  return aliases;
}

StatusOr<DataTable> CsvLoader::Load(const std::string& path, const CsvLoadOptions& options) {
  std::ifstream file(path);
  if (!file.is_open()) {
    return Status::Error(ErrorCode::FileError, "Failed to open CSV file: " + path);
  }

  std::string line;
  if (!std::getline(file, line)) {
    return Status::Error(ErrorCode::ParseError, "CSV file is empty: " + path);
  }

  auto header_or = ParseCsvLine(line);
  if (!header_or.ok()) {
    return header_or.status();
  }

  DataTable table;
  table.original_headers = std::move(header_or.value());
  table.canonical_headers.reserve(table.original_headers.size());

  for (std::size_t i = 0; i < table.original_headers.size(); ++i) {
    std::string canonical = CanonicalizeName(table.original_headers[i]);
    auto alias_it = options.header_aliases.find(canonical);
    if (alias_it != options.header_aliases.end()) {
      // 可选覆盖：将数据集特定表头映射为调用方定义的规范名。
      canonical = CanonicalizeName(alias_it->second);
    }

    if (canonical.empty()) {
      return Status::Error(ErrorCode::ParseError,
                           "Header resolved to empty canonical name at index " +
                               std::to_string(i));
    }

    if (table.canonical_col_index.find(canonical) != table.canonical_col_index.end()) {
      return Status::Error(ErrorCode::ParseError,
                           "Duplicate canonical header detected: " + canonical);
    }

    table.canonical_headers.push_back(canonical);
    table.canonical_col_index[canonical] = i;
  }

  // 从表头之后读取数据行。为增强鲁棒性，会跳过空行。
  std::size_t line_no = 1;
  while (std::getline(file, line)) {
    ++line_no;
    std::string trimmed = Trim(line);
    if (trimmed.empty()) {
      continue;
    }

    auto row_or = ParseCsvLine(trimmed);
    if (!row_or.ok()) {
      return Status::Error(ErrorCode::ParseError,
                           "CSV parse error at line " + std::to_string(line_no) + ": " +
                               row_or.status().message);
    }

    std::vector<std::string> row = std::move(row_or.value());
    if (row.size() != table.original_headers.size()) {
      return Status::Error(
          ErrorCode::ParseError,
          "CSV column mismatch at line " + std::to_string(line_no) + ": expected " +
              std::to_string(table.original_headers.size()) + " got " +
              std::to_string(row.size()));
    }

    table.rows.push_back(std::move(row));
  }

  return table;
}

}  // 命名空间 dp
