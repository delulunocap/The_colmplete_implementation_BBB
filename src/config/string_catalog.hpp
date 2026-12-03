#pragma once

#include "../common/result.hpp"
#include <memory>
#include <string>
#include <unordered_map>

namespace config {

class StringCatalog {
 public:
  static common::Result<void> load_from_file(const std::string& strings_path);

  static common::Result<std::string> get(const std::string& key);
  static common::Result<std::string> get_nested(const std::string& path);

  static common::Result<std::string> get_or(const std::string& key,
                                             const std::string& default_value);

  static common::Result<bool> has_key(const std::string& key);

  static common::Result<void> reload(const std::string& strings_path);

  static common::Result<void> set_locale(const std::string& locale);
  static std::string get_current_locale();

 private:
  static std::unordered_map<std::string, std::string> strings_;
  static std::string current_locale_;
  static bool is_loaded_;

  static std::string normalize_key(const std::string& key);
  static common::Result<void> parse_json_strings(const std::string& json_content);
};

}  // namespace config
