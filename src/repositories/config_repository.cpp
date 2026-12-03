#include "config_repository.hpp"
#include "../database/connection_factory.hpp"
#include "../common/logger.hpp"
#include <sqlite3.h>

namespace repositories {

common::Result<std::string> ConfigRepository::get(const std::string& key) {
  auto conn = database::ConnectionFactory::acquire_connection().value();
  if (!conn->is_valid()) return common::Error(common::ErrorCode::DATABASE_CONNECTION_FAILED, "Invalid");

  const char* sql = "SELECT value FROM configuration_settings WHERE key = ?;";
  sqlite3_stmt* stmt = nullptr;
  sqlite3_prepare_v2(conn->get(), sql, -1, &stmt, nullptr);
  sqlite3_bind_text(stmt, 1, key.c_str(), -1, SQLITE_TRANSIENT);

  std::string result;
  if (sqlite3_step(stmt) == SQLITE_ROW) {
    const char* val = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 0));
    result = val ? val : "";
  }
  sqlite3_finalize(stmt);
  return result.empty() ? common::Error(common::ErrorCode::NOT_FOUND, "Config key not found") : result;
}

common::Result<void> ConfigRepository::set(const std::string& key, const std::string& value) {
  auto conn = database::ConnectionFactory::acquire_connection().value();
  if (!conn->is_valid()) return common::Error(common::ErrorCode::DATABASE_CONNECTION_FAILED, "Invalid");

  const char* sql = "INSERT OR REPLACE INTO configuration_settings (id, key, value, updated_at) VALUES (?, ?, ?, datetime('now'));";
  sqlite3_stmt* stmt = nullptr;
  sqlite3_prepare_v2(conn->get(), sql, -1, &stmt, nullptr);
  sqlite3_bind_text(stmt, 1, key.c_str(), -1, SQLITE_TRANSIENT);
  sqlite3_bind_text(stmt, 2, key.c_str(), -1, SQLITE_TRANSIENT);
  sqlite3_bind_text(stmt, 3, value.c_str(), -1, SQLITE_TRANSIENT);

  int rc = sqlite3_step(stmt);
  sqlite3_finalize(stmt);
  common::Logger::info("Config set: %s", key.c_str());
  return rc == SQLITE_DONE ? common::Result<void>() : common::Error(common::ErrorCode::DATABASE_QUERY_FAILED, "Set failed");
}

} // namespace repositories
