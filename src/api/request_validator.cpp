#include "request_validator.hpp"
#include <algorithm>
#include <cctype>

namespace api {

common::Result<void> RequestValidator::validate_string_length(
    const std::string& value, int min_len, int max_len,
    const std::string& field_name) {

  if (static_cast<int>(value.length()) < min_len) {
    return common::Error(common::ErrorCode::INVALID_ARGUMENT,
      field_name + " must be at least " + std::to_string(min_len) + " characters");
  }

  if (static_cast<int>(value.length()) > max_len) {
    return common::Error(common::ErrorCode::INVALID_ARGUMENT,
      field_name + " must be at most " + std::to_string(max_len) + " characters");
  }

  return common::Result<void>();
}

common::Result<void> RequestValidator::validate_non_empty_string(
    const std::string& value, const std::string& field_name) {

  if (value.empty()) {
    return common::Error(common::ErrorCode::INVALID_ARGUMENT,
      field_name + " cannot be empty");
  }

  return common::Result<void>();
}

common::Result<void> RequestValidator::validate_int_range(
    int value, int min_val, int max_val, const std::string& field_name) {

  if (value < min_val) {
    return common::Error(common::ErrorCode::INVALID_ARGUMENT,
      field_name + " must be at least " + std::to_string(min_val));
  }

  if (value > max_val) {
    return common::Error(common::ErrorCode::INVALID_ARGUMENT,
      field_name + " must be at most " + std::to_string(max_val));
  }

  return common::Result<void>();
}

common::Result<void> RequestValidator::validate_float_range(
    float value, float min_val, float max_val, const std::string& field_name) {

  if (value < min_val) {
    return common::Error(common::ErrorCode::INVALID_ARGUMENT,
      field_name + " must be at least " + std::to_string(min_val));
  }

  if (value > max_val) {
    return common::Error(common::ErrorCode::INVALID_ARGUMENT,
      field_name + " must be at most " + std::to_string(max_val));
  }

  return common::Result<void>();
}

common::Result<void> RequestValidator::validate_enum_value(
    const std::string& value, const std::vector<std::string>& allowed_values,
    const std::string& field_name) {

  if (std::find(allowed_values.begin(), allowed_values.end(), value)
      == allowed_values.end()) {
    return common::Error(common::ErrorCode::INVALID_ARGUMENT,
      field_name + " has invalid value: " + value);
  }

  return common::Result<void>();
}

common::Result<void> RequestValidator::validate_uuid_format(
    const std::string& uuid_str, const std::string& field_name) {

  // UUID format: xxxxxxxx-xxxx-xxxx-xxxx-xxxxxxxxxxxx (36 chars)
  if (uuid_str.length() != 36) {
    return common::Error(common::ErrorCode::INVALID_ARGUMENT,
      field_name + " has invalid UUID format");
  }

  // Check hyphens at correct positions
  if (uuid_str[8] != '-' || uuid_str[13] != '-' ||
      uuid_str[18] != '-' || uuid_str[23] != '-') {
    return common::Error(common::ErrorCode::INVALID_ARGUMENT,
      field_name + " has invalid UUID format");
  }

  // Check all other characters are hex digits
  for (size_t i = 0; i < uuid_str.length(); ++i) {
    if (i == 8 || i == 13 || i == 18 || i == 23) continue;
    if (!std::isxdigit(uuid_str[i])) {
      return common::Error(common::ErrorCode::INVALID_ARGUMENT,
        field_name + " has invalid UUID format");
    }
  }

  return common::Result<void>();
}

bool RequestValidator::contains_sql_injection_markers(const std::string& value) {
  // Check for common SQL injection patterns
  static const std::vector<std::string> sql_markers = {
    "'; DROP", "'; DELETE", "'; UPDATE", "'; INSERT",
    "\" OR \"", "\" AND \"", "--", "/*", "*/", "xp_", "sp_"
  };

  std::string upper_value = value;
  std::transform(upper_value.begin(), upper_value.end(),
                 upper_value.begin(), ::toupper);

  for (const auto& marker : sql_markers) {
    if (upper_value.find(marker) != std::string::npos) {
      return true;
    }
  }

  return false;
}

std::string RequestValidator::escape_html(const std::string& input) {
  std::string output;
  for (char c : input) {
    switch (c) {
      case '&':  output += "&amp;"; break;
      case '<':  output += "&lt;"; break;
      case '>':  output += "&gt;"; break;
      case '"':  output += "&quot;"; break;
      case '\'': output += "&#39;"; break;
      default:   output += c; break;
    }
  }
  return output;
}

} // namespace api
