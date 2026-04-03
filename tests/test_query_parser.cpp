#include <filesystem>
#include <fstream>
#include <string>

#include "query/query_parser.h"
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

}  // 匿名命名空间

int main() {
  using namespace dp;

  const auto script_path = WriteTempFile(
      "dp_test_parser.txt",
      "type=mean epsilon=0.3 column=age where=sex:Male clip=18:90\n"
      "type=mode epsilon=0.4 column=occupation where=sex:Female "
      "candidates=Sales|Tech-support\n"
      "type=mean epsilon=oops column=age clip=0:100\n");

  auto parsed_or = QueryParser::ParseFile(script_path.string());
  EXPECT_TRUE(parsed_or.ok());

  const auto& parsed = parsed_or.value();
  EXPECT_EQ(parsed.size(), static_cast<std::size_t>(3));

  EXPECT_TRUE(parsed[0].status.ok());
  EXPECT_TRUE(parsed[0].spec.has_value());
  EXPECT_TRUE(parsed[0].spec->type == QueryType::Mean);

  const auto* mean_payload = std::get_if<MeanQueryPayload>(&parsed[0].spec->payload);
  EXPECT_TRUE(mean_payload != nullptr);
  EXPECT_NEAR(mean_payload->clip_min, 18.0, 1e-12);
  EXPECT_NEAR(mean_payload->clip_max, 90.0, 1e-12);

  EXPECT_TRUE(parsed[1].status.ok());
  EXPECT_TRUE(parsed[1].spec.has_value());
  EXPECT_TRUE(parsed[1].spec->type == QueryType::Mode);

  const auto* mode_payload = std::get_if<ModeQueryPayload>(&parsed[1].spec->payload);
  EXPECT_TRUE(mode_payload != nullptr);
  EXPECT_EQ(mode_payload->candidates.size(), static_cast<std::size_t>(2));

  EXPECT_TRUE(!parsed[2].status.ok());
  EXPECT_TRUE(!parsed[2].spec.has_value());

  return 0;
}
