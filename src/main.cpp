#include <cstdint>
#include <exception>
#include <iostream>
#include <random>
#include <string>

#include "cli/engine.h"
#include "common/errors.h"

namespace {

void PrintUsage(std::ostream& out) {
  out << "Usage:\n"
      << "  dp_cli --csv <path> --queries <path> --epsilon-total <value> [--seed <uint64>]"
      << " [--aliases <path>]\n\n"
      << "Options:\n"
      << "  --csv            CSV dataset path\n"
      << "  --queries        Query script path\n"
      << "  --epsilon-total  Total privacy budget epsilon (>0)\n"
      << "  --seed           RNG seed (optional, default random_device)\n"
      << "  --aliases        Header alias map file (source=target per line, optional)\n"
      << "  --help           Show this help\n";
}

dp::StatusOr<double> ParseDoubleStrict(const std::string& value) {
  try {
    std::size_t processed = 0;
    double parsed = std::stod(value, &processed);
    if (processed != value.size()) {
      return dp::Status::Error(dp::ErrorCode::ParseError,
                               "Invalid floating-point value: " + value);
    }
    return parsed;
  } catch (const std::exception&) {
    return dp::Status::Error(dp::ErrorCode::ParseError,
                             "Invalid floating-point value: " + value);
  }
}

dp::StatusOr<std::uint64_t> ParseUint64Strict(const std::string& value) {
  try {
    std::size_t processed = 0;
    std::uint64_t parsed = std::stoull(value, &processed);
    if (processed != value.size()) {
      return dp::Status::Error(dp::ErrorCode::ParseError,
                               "Invalid unsigned integer value: " + value);
    }
    return parsed;
  } catch (const std::exception&) {
    return dp::Status::Error(dp::ErrorCode::ParseError,
                             "Invalid unsigned integer value: " + value);
  }
}

}  // 匿名命名空间

int main(int argc, char** argv) {
  dp::CliOptions options;
  bool seed_provided = false;

  for (int i = 1; i < argc; ++i) {
    const std::string arg = argv[i];

    if (arg == "--help") {
      PrintUsage(std::cout);
      return 0;
    }

    auto require_next = [&](const std::string& flag) -> const char* {
      if (i + 1 >= argc) {
        std::cerr << "Missing value for " << flag << "\n";
        return nullptr;
      }
      ++i;
      return argv[i];
    };

    if (arg == "--csv") {
      const char* value = require_next(arg);
      if (value == nullptr) {
        return 1;
      }
      options.csv_path = value;
    } else if (arg == "--queries") {
      const char* value = require_next(arg);
      if (value == nullptr) {
        return 1;
      }
      options.queries_path = value;
    } else if (arg == "--epsilon-total") {
      const char* value = require_next(arg);
      if (value == nullptr) {
        return 1;
      }
      auto parsed_or = ParseDoubleStrict(value);
      if (!parsed_or.ok()) {
        std::cerr << parsed_or.status().message << "\n";
        return 1;
      }
      options.epsilon_total = parsed_or.value();
    } else if (arg == "--seed") {
      const char* value = require_next(arg);
      if (value == nullptr) {
        return 1;
      }
      auto parsed_or = ParseUint64Strict(value);
      if (!parsed_or.ok()) {
        std::cerr << parsed_or.status().message << "\n";
        return 1;
      }
      options.seed = parsed_or.value();
      seed_provided = true;
    } else if (arg == "--aliases") {
      const char* value = require_next(arg);
      if (value == nullptr) {
        return 1;
      }
      options.alias_path = value;
    } else {
      std::cerr << "Unknown argument: " << arg << "\n";
      PrintUsage(std::cerr);
      return 1;
    }
  }

  if (options.csv_path.empty() || options.queries_path.empty() ||
      options.epsilon_total <= 0.0) {
    std::cerr << "Missing required arguments or invalid epsilon-total.\n";
    PrintUsage(std::cerr);
    return 1;
  }

  if (!seed_provided) {
    std::random_device rd;
    options.seed = (static_cast<std::uint64_t>(rd()) << 32U) ^ rd();
  }

  dp::Engine engine;
  return engine.Run(options, std::cout, std::cerr);
}
