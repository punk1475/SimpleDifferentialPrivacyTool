#pragma once

#include <string>
#include <vector>

#include "common/errors.h"
#include "common/types.h"

namespace dp {

class QueryParser {
 public:
  static StatusOr<std::vector<ParsedQueryLine>> ParseFile(const std::string& path);

 private:
  static ParsedQueryLine ParseLine(const std::string& raw_line, std::size_t line_no);
};

}  // 命名空间 dp
