#include "runtime_config.hpp"
#include "../common/logger.hpp"
#include "../database/connection_factory.hpp"
#include <sqlite3.h>
#include <stdexcept>

namespace config {

RuntimeConfig::RuntimeConfig() {}

RuntimeConfig::~RuntimeConfig() {}

common::Result<std::string> RuntimeConfig::get(const std::string& key) {
  common::Lock lock(lock_);
  auto it = settings_.find(key);
  if (it == settings_.end()) {
    return common::Error(common::ErrorCode::NOT_FOUND,
                         "Configuration key not found: " + key);
  }
  return it->second;
}

common::Result<int> RuntimeConfig::get_int(const std::string& key) {
  auto result = get(key);
  if (!result.is_ok()) return result.error();
  try {
    return std::stoi(result.value());
  } catch (const std::exception& e) {
    return common::Error(common::ErrorCode::INVALID_ARGUMENT,
                         "Cannot convert to int: " + key);
  }
}

common::Result<bool> RuntimeConfig::get_bool(const std::string& key) {
  auto result = get(key);
  if (!result.is_ok()) return result.error();
  std::string val = result.value();
  if (val == "true" || val == "1" || val == "yes") return true;
  if (val == "false" || val == "0" || val == "no") return false;
  return common::Error(common::ErrorCode::INVALID_ARGUMENT,
                       "Cannot convert to bool: " + key);
}

common::Result<double> RuntimeConfig::get_double(const std::string& key) {
  auto result = get(key);
  if (!result.is_ok()) return result.error();
  try {
    return std::stod(result.value());
  } catch (const std::exception& e) {
    return common::Error(common::ErrorCode::INVALID_ARGUMENT,
                         "Cannot convert to double: " + key);
  }
}

common::Result<void> RuntimeConfig::set(const std::string& key,
                                        const std::string& value) {
  {
    common::Lock lock(lock_);
    settings_[key] = value;
  }

  // Persist to database
  auto db_result = save_to_database();
  if (!db_result.is_ok()) {
    common::Logger::warn("Failed to persist config key: %s", key.c_str());
  }

  // Notify subscribers
  return notify_subscribers(key, value);
}

common::Result<void> RuntimeConfig::set_int(const std::string& key, int value) {
  return set(key, std::to_string(value));
}

common::Result<void> RuntimeConfig::set_bool(const std::string& key,
                                             bool value) {
  return set(key, value ? "true" : "false");
}

common::Result<void> RuntimeConfig::set_double(const std::string& key,
                                               double value) {
  return set(key, std::to_string(value));
}

common::Result<void> RuntimeConfig::subscribe(const std::string& key,
                                              ChangeCallback callback) {
  common::Lock lock(lock_);
  callbacks_[key] = callback;
  common::Logger::debug("Subscribed to config key: %s", key.c_str());
  return common::Result<void>();
}

common::Result<void> RuntimeConfig::unsubscribe(const std::string& key) {
  common::Lock lock(lock_);
  callbacks_.erase(key);
  common::Logger::debug("Unsubscribed from config key: %s", key.c_str());
  return common::Result<void>();
}

common::Result<void> RuntimeConfig::save_to_database() {
  auto conn_result = database::ConnectionFactory::acquire_connection();
  if (!conn_result.is_ok()) return conn_result.error();

  auto conn = conn_result.value();
  if (!conn->is_valid()) {
    return common::Error(common::ErrorCode::DATABASE_CONNECTION_FAILED,
                         "Invalid database connection");
  }

  common::Lock lock(lock_);

  for (const auto& [key, value] : settings_) {
    const char* sql =
        "INSERT OR REPLACE INTO configuration_settings (key, value, "
        "updated_at) VALUES (?, ?, datetime('now'));";

    sqlite3_stmt* stmt = nullptr;
    int rc = sqlite3_prepare_v2(conn->get(), sql, -1, &stmt, nullptr);
    if (rc != SQLITE_OK) {
      common::Logger::error("Failed to prepare statement: %s",
                            sqlite3_errmsg(conn->get()));
      return common::Error(common::ErrorCode::DATABASE_QUERY_FAILED,
                           "Failed to prepare statement");
    }

    sqlite3_bind_text(stmt, 1, key.c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 2, value.c_str(), -1, SQLITE_TRANSIENT);

    rc = sqlite3_step(stmt);
    if (rc != SQLITE_DONE) {
      common::Logger::error("Failed to save config: %s",
                            sqlite3_errmsg(conn->get()));
      sqlite3_finalize(stmt);
      return common::Error(common::ErrorCode::DATABASE_QUERY_FAILED,
                           "Failed to save config");
    }
    sqlite3_finalize(stmt);
  }

  common::Logger::debug("Configuration saved to database");
  return common::Result<void>();
}

common::Result<void> RuntimeConfig::load_from_database() {
  auto conn_result = database::ConnectionFactory::acquire_connection();
  if (!conn_result.is_ok()) return conn_result.error();

  auto conn = conn_result.value();
  if (!conn->is_valid()) {
    return common::Error(common::ErrorCode::DATABASE_CONNECTION_FAILED,
                         "Invalid database connection");
  }

  const char* sql = "SELECT key, value FROM configuration_settings;";
  sqlite3_stmt* stmt = nullptr;
  int rc = sqlite3_prepare_v2(conn->get(), sql, -1, &stmt, nullptr);
  if (rc != SQLITE_OK) {
    common::Logger::error("Failed to prepare query: %s",
                          sqlite3_errmsg(conn->get()));
    return common::Error(common::ErrorCode::DATABASE_QUERY_FAILED,
                         "Failed to prepare query");
  }

  {
    common::Lock lock(lock_);
    settings_.clear();

    while (sqlite3_step(stmt) == SQLITE_ROW) {
      const char* key =
          reinterpret_cast<const char*>(sqlite3_column_text(stmt, 0));
      const char* value =
          reinterpret_cast<const char*>(sqlite3_column_text(stmt, 1));

      if (key && value) {
        settings_[key] = value;
      }
    }
  }

  sqlite3_finalize(stmt);
  common::Logger::info("Loaded %zu configuration settings from database",
                       settings_.size());
  return common::Result<void>();
}

common::Result<std::unordered_map<std::string, std::string>>
RuntimeConfig::get_all_settings() {
  common::Lock lock(lock_);
  return settings_;
}

common::Result<void> RuntimeConfig::delete_key(const std::string& key) {
  {
    common::Lock lock(lock_);
    settings_.erase(key);
  }

  auto conn_result = database::ConnectionFactory::acquire_connection();
  if (!conn_result.is_ok()) return conn_result.error();

  auto conn = conn_result.value();
  if (!conn->is_valid()) {
    return common::Error(common::ErrorCode::DATABASE_CONNECTION_FAILED,
                         "Invalid database connection");
  }

  const char* sql = "DELETE FROM configuration_settings WHERE key = ?;";
  sqlite3_stmt* stmt = nullptr;
  int rc = sqlite3_prepare_v2(conn->get(), sql, -1, &stmt, nullptr);
  if (rc != SQLITE_OK) {
    return common::Error(common::ErrorCode::DATABASE_QUERY_FAILED,
                         "Failed to prepare delete statement");
  }

  sqlite3_bind_text(stmt, 1, key.c_str(), -1, SQLITE_TRANSIENT);
  rc = sqlite3_step(stmt);
  sqlite3_finalize(stmt);

  if (rc != SQLITE_DONE) {
    return common::Error(common::ErrorCode::DATABASE_QUERY_FAILED,
                         "Failed to delete key");
  }

  common::Logger::debug("Deleted config key: %s", key.c_str());
  return common::Result<void>();
}

common::Result<void> RuntimeConfig::notify_subscribers(
    const std::string& key, const std::string& value) {
  common::Lock lock(lock_);
  auto it = callbacks_.find(key);
  if (it != callbacks_.end()) {
    try {
      it->second(key, value);
    } catch (const std::exception& e) {
      common::Logger::error("Callback error for key %s: %s", key.c_str(),
                            e.what());
    }
  }
  return common::Result<void>();
}

}  // namespace config
