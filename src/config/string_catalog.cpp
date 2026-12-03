#include "string_catalog.hpp"
#include "../common/logger.hpp"
#include <fstream>
#include <sstream>
#include <regex>

namespace config {

std::unordered_map<std::string, std::string> StringCatalog::strings_;
std::string StringCatalog::current_locale_ = "en";
bool StringCatalog::is_loaded_ = false;

common::Result<void> StringCatalog::load_from_file(
    const std::string& strings_path) {
  std::ifstream file(strings_path);
  if (!file.is_open()) {
    common::Logger::error("Cannot open strings file: %s",
                          strings_path.c_str());
    return common::Error(common::ErrorCode::NOT_FOUND,
                         "Strings file not found: " + strings_path);
  }

  try {
    std::stringstream buffer;
    buffer << file.rdbuf();
    std::string json_content = buffer.str();

    auto parse_result = parse_json_strings(json_content);
    if (!parse_result.is_ok()) return parse_result;

    is_loaded_ = true;
    common::Logger::info("Strings loaded successfully from %s",
                         strings_path.c_str());
    return common::Result<void>();
  } catch (const std::exception& e) {
    common::Logger::error("Error loading strings: %s", e.what());
    return common::Error(common::ErrorCode::INVALID_ARGUMENT,
                         "Failed to load strings: " + std::string(e.what()));
  }
}

common::Result<void> StringCatalog::parse_json_strings(
    const std::string& json_content) {
  strings_.clear();

  // Simple JSON parser for flat key-value pairs using regex
  // Format: "key": "value" - supports nested keys like dashboard.sensor.online
  std::regex pattern("\"([^\"]+)\"\\s*:\\s*\"([^\"]*)\"");
  std::sregex_iterator iter(json_content.begin(), json_content.end(),
                             pattern);
  std::sregex_iterator end;

  int count = 0;
  while (iter != end) {
    std::smatch match = *iter;
    std::string key = match[1].str();
    std::string value = match[2].str();

    // Simple unescape for common JSON escape sequences
    std::regex escape_quotes("\\\\\"");
    std::regex escape_backslash("\\\\\\\\");
    value = std::regex_replace(value, escape_quotes, "\"");
    value = std::regex_replace(value, escape_backslash, "\\");

    strings_[key] = value;
    count++;
    ++iter;
  }

  if (count == 0) {
    common::Logger::warn("No strings parsed from JSON file");
    return common::Error(common::ErrorCode::INVALID_ARGUMENT,
                         "No valid strings found in JSON file");
  }

  common::Logger::debug("Parsed %d strings from JSON file", count);
  return common::Result<void>();
}

common::Result<std::string> StringCatalog::get(const std::string& key) {
  if (!is_loaded_) {
    return common::Error(common::ErrorCode::INVALID_STATE,
                         "String catalog not loaded");
  }

  auto it = strings_.find(key);
  if (it != strings_.end()) {
    return it->second;
  }

  return common::Error(common::ErrorCode::NOT_FOUND,
                       "String key not found: " + key);
}

common::Result<std::string> StringCatalog::get_nested(
    const std::string& path) {
  if (!is_loaded_) {
    return common::Error(common::ErrorCode::INVALID_STATE,
                         "String catalog not loaded");
  }

  // Direct lookup using dot-notation as key
  auto it = strings_.find(path);
  if (it != strings_.end()) {
    return it->second;
  }

  return common::Error(common::ErrorCode::NOT_FOUND,
                       "String path not found: " + path);
}

common::Result<std::string> StringCatalog::get_or(
    const std::string& key, const std::string& default_value) {
  auto result = get_nested(key);
  if (!result.is_ok()) {
    common::Logger::debug("String key not found, using default: %s",
                          key.c_str());
    return default_value;
  }
  return result;
}

common::Result<bool> StringCatalog::has_key(const std::string& key) {
  if (!is_loaded_) {
    return false;
  }
  return strings_.find(key) != strings_.end();
}

common::Result<void> StringCatalog::reload(const std::string& strings_path) {
  is_loaded_ = false;
  strings_.clear();
  return load_from_file(strings_path);
}

common::Result<void> StringCatalog::set_locale(const std::string& locale) {
  if (locale.empty()) {
    return common::Error(common::ErrorCode::INVALID_ARGUMENT,
                         "Locale cannot be empty");
  }
  current_locale_ = locale;
  common::Logger::debug("Locale set to: %s", locale.c_str());
  return common::Result<void>();
}

std::string StringCatalog::get_current_locale() { return current_locale_; }

}  // namespace config
