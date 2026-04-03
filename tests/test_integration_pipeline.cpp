#include <filesystem>
#include <fstream>
#include <sstream>
#include <string>

#include "cli/engine.h"
#include "test_utils.h"

namespace {

std::filesystem::path WriteTempFile(const std::string& filename,
                                    const std::string& content) {
  std::filesystem::path path = std::filesystem::temp_directory_path() / filename;
  std::ofstream out(path);
  out << content;
  out.close();
  return path;
}

std::size_t CountLines(const std::string& text) {
  std::size_t count = 0;
  std::istringstream iss(text);
  std::string line;
  while (std::getline(iss, line)) {
    if (!line.empty()) {
      ++count;
    }
  }
  return count;
}

}  // 匿名命名空间

int main() {
  using namespace dp;

  const auto csv_path = WriteTempFile(
      "dp_test_integration.csv",
      "age,sex,occupation\n"
      "39,Male,Sales\n"
      "42,Male,Sales\n"
      "25,Female,Tech-support\n"
      "28,Female,Sales\n");

  const auto query_path = WriteTempFile(
      "dp_test_integration_queries.txt",
      "type=mean epsilon=0.4 column=age where=sex:Male clip=18:90\n"
      "type=mean epsilon=oops column=age where=sex:Male clip=18:90\n"
      "type=mode epsilon=0.4 column=occupation where=sex:Female "
      "candidates=Sales|Tech-support\n"
      "type=mean epsilon=0.4 column=age where=sex:Female clip=18:90\n");

  CliOptions options;
  options.csv_path = csv_path.string();
  options.queries_path = query_path.string();
  options.epsilon_total = 1.0;
  options.seed = 42;

  Engine engine;
  std::ostringstream out1;
  std::ostringstream err1;
  int code1 = engine.Run(options, out1, err1);

  EXPECT_EQ(code1, 0);
  EXPECT_TRUE(err1.str().empty());
  EXPECT_EQ(CountLines(out1.str()), static_cast<std::size_t>(4));

  const std::string output1 = out1.str();
  EXPECT_TRUE(output1.find("\"status\":\"ok\"") != std::string::npos);
  EXPECT_TRUE(output1.find("\"parse_error\"") != std::string::npos ||
              output1.find("\"invalid_query_parameters\"") != std::string::npos);
  EXPECT_TRUE(output1.find("\"budget_exceeded\"") != std::string::npos);

  std::ostringstream out2;
  std::ostringstream err2;
  int code2 = engine.Run(options, out2, err2);
  EXPECT_EQ(code2, 0);
  EXPECT_TRUE(err2.str().empty());
  EXPECT_EQ(out1.str(), out2.str());

  return 0;
}
