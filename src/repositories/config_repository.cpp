#include "config_repository.hpp"
#include "../common/logger.hpp"
#include "../common/time_utils.hpp"
#include <sqlite3.h>

namespace repositories {

common::Result<std::string> ConfigRepository::get(const std::string& key) {
  try {
    auto conn_result = database::ConnectionFactory::acquire_connection();
    if (!conn_result.is_ok()) return conn_result.error();

    auto conn = conn_result.value();
    if (!conn->is_valid()) {
      return common::Error(common::ErrorCode::DATABASE_CONNECTION_FAILED, "Invalid connection");
    }

    const char* sql = "SELECT value FROM configuration WHERE key = ?;";
    sqlite3_stmt* stmt = nullptr;
    int rc = sqlite3_prepare_v2(conn->get(), sql, -1, &stmt, nullptr);

    if (rc != SQLITE_OK) {
      return common::Error(common::ErrorCode::DATABASE_QUERY_FAILED, "Failed to prepare");
    }

    sqlite3_bind_text(stmt, 1, key.c_str(), -1, SQLITE_STATIC);

    if (sqlite3_step(stmt) == SQLITE_ROW) {
      const char* value = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 0));
      std::string result = value ? value : "";
      sqlite3_finalize(stmt);
      return result;
    }

    sqlite3_finalize(stmt);
    return common::Error(common::ErrorCode::NOT_FOUND, "Configuration key not found");
  } catch (const std::exception& e) {
    common::Logger::error("Get config failed: %s", e.what());
    return common::Error(common::ErrorCode::INTERNAL_ERROR, e.what());
  }
}

common::Result<void> ConfigRepository::set(const std::string& key, const std::string& value) {
  sqlite3_stmt* stmt = nullptr;
  try {
    auto conn_result = database::ConnectionFactory::acquire_connection();
    if (!conn_result.is_ok()) return conn_result.error();

    auto conn = conn_result.value();
    if (!conn->is_valid()) {
      return common::Error(common::ErrorCode::DATABASE_CONNECTION_FAILED, "Invalid connection");
    }

    const char* sql = "INSERT OR REPLACE INTO configuration (key, value, updated_at) VALUES (?, ?, ?);";
    int rc = sqlite3_prepare_v2(conn->get(), sql, -1, &stmt, nullptr);

    if (rc != SQLITE_OK) {
      return common::Error(common::ErrorCode::DATABASE_QUERY_FAILED, "Failed to prepare");
    }

    std::string now = common::current_iso8601();

    sqlite3_bind_text(stmt, 1, key.c_str(), -1, SQLITE_STATIC);
    sqlite3_bind_text(stmt, 2, value.c_str(), -1, SQLITE_STATIC);
    sqlite3_bind_text(stmt, 3, now.c_str(), -1, SQLITE_STATIC);

    rc = sqlite3_step(stmt);
    sqlite3_finalize(stmt);

    if (rc != SQLITE_DONE) {
      return common::Error(common::ErrorCode::DATABASE_QUERY_FAILED, "Failed to set config");
    }

    common::Logger::info("Config updated: %s", key.c_str());
    return common::Result<void>();
  } catch (const std::exception& e) {
    if (stmt) sqlite3_finalize(stmt);
    common::Logger::error("Set config failed: %s", e.what());
    return common::Error(common::ErrorCode::INTERNAL_ERROR, e.what());
  }
}

} // namespace repositories
