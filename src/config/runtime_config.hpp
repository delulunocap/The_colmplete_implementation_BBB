#pragma once

#include "../common/result.hpp"
#include "../common/thread_utils.hpp"
#include <memory>
#include <string>
#include <unordered_map>
#include <functional>

namespace config {

class RuntimeConfig {
 public:
  using ChangeCallback =
      std::function<void(const std::string& key, const std::string& value)>;

  RuntimeConfig();
  ~RuntimeConfig();

  common::Result<std::string> get(const std::string& key);
  common::Result<int> get_int(const std::string& key);
  common::Result<bool> get_bool(const std::string& key);
  common::Result<double> get_double(const std::string& key);

  common::Result<void> set(const std::string& key, const std::string& value);
  common::Result<void> set_int(const std::string& key, int value);
  common::Result<void> set_bool(const std::string& key, bool value);
  common::Result<void> set_double(const std::string& key, double value);

  common::Result<void> subscribe(const std::string& key,
                                 ChangeCallback callback);
  common::Result<void> unsubscribe(const std::string& key);

  common::Result<void> save_to_database();
  common::Result<void> load_from_database();

  common::Result<std::unordered_map<std::string, std::string>>
  get_all_settings();

  common::Result<void> delete_key(const std::string& key);

 private:
  std::unordered_map<std::string, std::string> settings_;
  std::unordered_map<std::string, ChangeCallback> callbacks_;
  mutable std::mutex lock_;

  common::Result<void> notify_subscribers(const std::string& key,
                                          const std::string& value);
};

}  // namespace config
