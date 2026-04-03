#pragma once

#include <string>
#include <vector>

namespace dp {

std::string Trim(const std::string& input);
std::string ToLowerAscii(const std::string& input);
std::string CanonicalizeName(const std::string& input);
std::vector<std::string> Split(const std::string& input, char delimiter, bool keep_empty);
std::string EscapeJsonString(const std::string& input);
bool IsMissingValue(const std::string& input);

}  // 命名空间 dp
