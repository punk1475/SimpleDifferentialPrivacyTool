#include <filesystem>
#include <fstream>
#include <string>

#include "data/csv_loader.h"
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

  const auto csv_path = WriteTempFile(
      "dp_test_loader.csv",
      "Age, Occupation, Sex\n"
      "39, Sales, Male\n"
      "28, Tech-support, Female\n"
      "?, Sales, Female\n");

  CsvLoadOptions options;
  options.header_aliases["occupation"] = "job";

  auto table_or = CsvLoader::Load(csv_path.string(), options);
  EXPECT_TRUE(table_or.ok());

  const DataTable& table = table_or.value();
  EXPECT_EQ(table.rows.size(), static_cast<std::size_t>(3));
  EXPECT_TRUE(table.canonical_col_index.find("age") != table.canonical_col_index.end());
  EXPECT_TRUE(table.canonical_col_index.find("job") != table.canonical_col_index.end());

  const auto bad_csv_path = WriteTempFile(
      "dp_test_loader_bad.csv",
      "a,b\n"
      "1\n");

  auto bad_or = CsvLoader::Load(bad_csv_path.string());
  EXPECT_TRUE(!bad_or.ok());

  return 0;
}
