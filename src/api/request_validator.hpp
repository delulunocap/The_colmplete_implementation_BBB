#pragma once

#include "../common/result.hpp"
#include <string>
#include <vector>

namespace api {

class RequestValidator {
public:
  // String validation
  static common::Result<void> validate_string_length(
    const std::string& value, int min_len, int max_len, const std::string& field_name);

  static common::Result<void> validate_non_empty_string(
    const std::string& value, const std::string& field_name);

  // Numeric validation
  static common::Result<void> validate_int_range(
    int value, int min_val, int max_val, const std::string& field_name);

  static common::Result<void> validate_float_range(
    float value, float min_val, float max_val, const std::string& field_name);

  // Enum validation
  static common::Result<void> validate_enum_value(
    const std::string& value, const std::vector<std::string>& allowed_values,
    const std::string& field_name);

  // UUID validation
  static common::Result<void> validate_uuid_format(
    const std::string& uuid_str, const std::string& field_name);

  // SQL injection prevention
  static bool contains_sql_injection_markers(const std::string& value);

  // XSS prevention
  static std::string escape_html(const std::string& input);
};

} // namespace api
