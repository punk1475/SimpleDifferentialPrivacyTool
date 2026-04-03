#pragma once

#include <ostream>

#include "common/types.h"

namespace dp {

class Engine {
 public:
  int Run(const CliOptions& options, std::ostream& out, std::ostream& err) const;
};

}  // 命名空间 dp
