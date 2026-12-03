#pragma once

#include <string>
#include <memory>

namespace api {

struct ErrorResponse {
  int code;
  std::string message;
};

template <typename T>
struct ApiResponse {
  bool success;
  T data;
  ErrorResponse error;

  static ApiResponse success_response(const T& response_data) {
    return ApiResponse{true, response_data, {0, ""}};
  }

  static ApiResponse error_response(int error_code, const std::string& message) {
    return ApiResponse{false, T(), {error_code, message}};
  }
};

template <>
struct ApiResponse<void> {
  bool success;
  ErrorResponse error;

  static ApiResponse success_response() {
    return ApiResponse{true, {0, ""}};
  }

  static ApiResponse error_response(int error_code, const std::string& message) {
    return ApiResponse{false, {error_code, message}};
  }
};

struct PaginatedResponse {
  int total;
  int page;
  int page_size;
  int total_pages;
};

}  // namespace api
