#pragma once

#include <string>
#include <unordered_map>
#include <vector>

#include "common/errors.h"
#include "common/types.h"

namespace dp {

using HeaderAliasMap = std::unordered_map<std::string, std::string>;

struct CsvLoadOptions {
  HeaderAliasMap header_aliases;
};

class CsvLoader {
 public:
  static StatusOr<DataTable> Load(const std::string& path,
                                  const CsvLoadOptions& options = CsvLoadOptions{});

  static StatusOr<HeaderAliasMap> LoadHeaderAliases(const std::string& path);

 private:
  static StatusOr<std::vector<std::string>> ParseCsvLine(const std::string& line);
};

}  // 命名空间 dp
