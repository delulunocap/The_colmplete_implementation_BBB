#pragma once

#include <string>
#include <variant>
#include <optional>
#include <memory>

namespace common {

enum class ErrorCode {
  // General
  OK = 0,
  UNKNOWN_ERROR = 1,
  INVALID_ARGUMENT = 2,
  NOT_FOUND = 3,
  ALREADY_EXISTS = 4,
  TIMEOUT = 5,
  INTERNAL_ERROR = 6,
  INVALID_STATE = 7,

  // Sensor errors
  SENSOR_POLL_FAILED = 100,
  SENSOR_NOT_FOUND = 101,
  SENSOR_INVALID_CONFIG = 102,
  SENSOR_OFFLINE = 103,
  SENSOR_READ_TIMEOUT = 104,

  // Output errors
  OUTPUT_NOT_FOUND = 200,
  OUTPUT_COMMAND_FAILED = 201,
  OUTPUT_INVALID_STATE = 202,
  OUTPUT_FAULT = 203,

  // Database errors
  DATABASE_CONNECTION_FAILED = 300,
  DATABASE_QUERY_FAILED = 301,
  DATABASE_SCHEMA_VERSION_MISMATCH = 302,

  // Configuration errors
  CONFIG_LOAD_FAILED = 400,
  CONFIG_INVALID_VALUE = 401,
  CONFIG_MISSING_KEY = 402,

  // HAL errors
  HAL_DEVICE_NOT_FOUND = 500,
  HAL_INTERFACE_ERROR = 501,
  HAL_TIMEOUT = 502,
};

class Error {
public:
  Error(ErrorCode code, const std::string& message)
      : code_(code), message_(message) {}

  ErrorCode code() const { return code_; }
  const std::string& message() const { return message_; }

  std::string to_string() const;

private:
  ErrorCode code_;
  std::string message_;
};

template <typename T>
class Result {
public:
  Result(const T& value) : data_(value) {}
  Result(T&& value) : data_(std::move(value)) {}
  Result(const Error& error) : data_(error) {}
  Result(Error&& error) : data_(std::move(error)) {}

  bool is_ok() const { return std::holds_alternative<T>(data_); }
  bool is_error() const { return std::holds_alternative<Error>(data_); }

  T& value() { return std::get<T>(data_); }
  const T& value() const { return std::get<T>(data_); }

  Error& error() { return std::get<Error>(data_); }
  const Error& error() const { return std::get<Error>(data_); }

  T& operator*() { return value(); }
  const T& operator*() const { return value(); }

  T* operator->() { return &value(); }
  const T* operator->() const { return &value(); }

  explicit operator bool() const { return is_ok(); }

private:
  std::variant<T, Error> data_;
};

// Specialization for void
template <>
class Result<void> {
public:
  Result() : error_(std::nullopt) {}
  Result(const Error& error) : error_(error) {}
  Result(Error&& error) : error_(std::move(error)) {}

  bool is_ok() const { return !error_.has_value(); }
  bool is_error() const { return error_.has_value(); }

  Error& error() { return error_.value(); }
  const Error& error() const { return error_.value(); }

  explicit operator bool() const { return is_ok(); }

private:
  std::optional<Error> error_;
};

} // namespace common
