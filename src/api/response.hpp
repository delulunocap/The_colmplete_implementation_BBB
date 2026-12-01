#pragma once

#include <string>
#include <optional>

namespace api {

struct ErrorInfo {
  int code;
  std::string message;
};

template <typename T>
struct ApiResponse {
  bool success;
  std::optional<T> data;
  std::optional<ErrorInfo> err;

  static ApiResponse ok(const T& data) {
    return ApiResponse{true, data, std::nullopt};
  }

  static ApiResponse error_response(int code, const std::string& message) {
    return ApiResponse{false, std::nullopt, ErrorInfo{code, message}};
  }
};

template <>
struct ApiResponse<void> {
  bool success;
  std::optional<ErrorInfo> err;

  static ApiResponse ok() {
    return ApiResponse{true, std::nullopt};
  }

  static ApiResponse error_response(int code, const std::string& message) {
    return ApiResponse{false, ErrorInfo{code, message}};
  }
};

} // namespace api
