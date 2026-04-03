#include "common/string_utils.h"

#include <algorithm>
#include <cctype>
#include <sstream>

namespace dp {

std::string Trim(const std::string& input) {
  std::size_t start = 0;
  while (start < input.size() && std::isspace(static_cast<unsigned char>(input[start])) != 0) {
    ++start;
  }

  std::size_t end = input.size();
  while (end > start && std::isspace(static_cast<unsigned char>(input[end - 1])) != 0) {
    --end;
  }

  return input.substr(start, end - start);
}

std::string ToLowerAscii(const std::string& input) {
  std::string output = input;
  std::transform(output.begin(), output.end(), output.begin(),
                 [](unsigned char ch) { return static_cast<char>(std::tolower(ch)); });
  return output;
}

std::string CanonicalizeName(const std::string& input) {
  std::string lowered = ToLowerAscii(Trim(input));
  std::string output;
  output.reserve(lowered.size());

  for (char ch : lowered) {
    if (std::isalnum(static_cast<unsigned char>(ch)) != 0) {
      output.push_back(ch);
    } else if (ch == ' ' || ch == '-' || ch == '.') {
      output.push_back('_');
    }
  }

  // 合并连续下划线，保证名称匹配行为稳定。
  std::string normalized;
  normalized.reserve(output.size());
  bool previous_was_underscore = false;
  for (char ch : output) {
    if (ch == '_') {
      if (!previous_was_underscore) {
        normalized.push_back(ch);
      }
      previous_was_underscore = true;
    } else {
      normalized.push_back(ch);
      previous_was_underscore = false;
    }
  }

  if (!normalized.empty() && normalized.front() == '_') {
    normalized.erase(normalized.begin());
  }
  if (!normalized.empty() && normalized.back() == '_') {
    normalized.pop_back();
  }

  return normalized;
}

std::vector<std::string> Split(const std::string& input, char delimiter, bool keep_empty) {
  std::vector<std::string> parts;
  std::string current;

  for (char ch : input) {
    if (ch == delimiter) {
      std::string token = Trim(current);
      if (keep_empty || !token.empty()) {
        parts.push_back(token);
      }
      current.clear();
    } else {
      current.push_back(ch);
    }
  }

  std::string token = Trim(current);
  if (keep_empty || !token.empty()) {
    parts.push_back(token);
  }

  return parts;
}

std::string EscapeJsonString(const std::string& input) {
  std::ostringstream oss;
  for (char ch : input) {
    switch (ch) {
      case '\\':
        oss << "\\\\";
        break;
      case '"':
        oss << "\\\"";
        break;
      case '\b':
        oss << "\\b";
        break;
      case '\f':
        oss << "\\f";
        break;
      case '\n':
        oss << "\\n";
        break;
      case '\r':
        oss << "\\r";
        break;
      case '\t':
        oss << "\\t";
        break;
      default:
        if (static_cast<unsigned char>(ch) < 0x20) {
          oss << "?";
        } else {
          oss << ch;
        }
    }
  }
  return oss.str();
}

bool IsMissingValue(const std::string& input) {
  std::string trimmed = Trim(input);
  return trimmed.empty() || trimmed == "?";
}

}  // 命名空间 dp
