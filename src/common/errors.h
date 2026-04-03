#pragma once

#include <string>
#include <utility>

namespace dp {

enum class ErrorCode {
  Ok = 0,
  ParseError,
  FileError,
  ColumnNotFound,
  InvalidNumericValue,
  EmptySubset,
  InvalidQueryParameters,
  BudgetExceeded,
  InternalError
};

inline const char* ErrorCodeName(ErrorCode code) {
  switch (code) {
    case ErrorCode::Ok:
      return "ok";
    case ErrorCode::ParseError:
      return "parse_error";
    case ErrorCode::FileError:
      return "file_error";
    case ErrorCode::ColumnNotFound:
      return "column_not_found";
    case ErrorCode::InvalidNumericValue:
      return "invalid_numeric_value";
    case ErrorCode::EmptySubset:
      return "empty_subset";
    case ErrorCode::InvalidQueryParameters:
      return "invalid_query_parameters";
    case ErrorCode::BudgetExceeded:
      return "budget_exceeded";
    case ErrorCode::InternalError:
      return "internal_error";
  }
  return "internal_error";
}

struct Status {
  ErrorCode code = ErrorCode::Ok;
  std::string message;

  bool ok() const { return code == ErrorCode::Ok; }

  static Status Ok() { return Status{}; }

  static Status Error(ErrorCode c, std::string msg) {
    Status s;
    s.code = c;
    s.message = std::move(msg);
    return s;
  }
};

template <typename T>
class StatusOr {
 public:
  StatusOr(const Status& status) : status_(status) {}
  StatusOr(Status&& status) : status_(std::move(status)) {}
  StatusOr(const T& value) : status_(Status::Ok()), value_(value) {}
  StatusOr(T&& value) : status_(Status::Ok()), value_(std::move(value)) {}

  bool ok() const { return status_.ok(); }
  const Status& status() const { return status_; }
  const T& value() const { return value_; }
  T& value() { return value_; }

 private:
  Status status_;
  T value_{};
};

}  // 命名空间 dp
