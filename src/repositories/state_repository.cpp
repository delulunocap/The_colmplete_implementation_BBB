#include "state_repository.hpp"
#include "../database/connection_factory.hpp"
#include "../common/logger.hpp"
#include <sqlite3.h>

namespace repositories {

common::Result<void> StateRepository::save_state(const std::string& state) {
  auto conn = database::ConnectionFactory::acquire_connection().value();
  if (!conn->is_valid()) return common::Error(common::ErrorCode::DATABASE_CONNECTION_FAILED, "Invalid");

  const char* sql = "INSERT OR REPLACE INTO system_state (id, state, updated_at) VALUES ('current', ?, datetime('now'));";
  sqlite3_stmt* stmt = nullptr;
  sqlite3_prepare_v2(conn->get(), sql, -1, &stmt, nullptr);
  sqlite3_bind_text(stmt, 1, state.c_str(), -1, SQLITE_TRANSIENT);

  int rc = sqlite3_step(stmt);
  sqlite3_finalize(stmt);
  common::Logger::info("State saved: %s", state.c_str());
  return rc == SQLITE_DONE ? common::Result<void>() : common::Error(common::ErrorCode::DATABASE_QUERY_FAILED, "Save failed");
}

common::Result<std::string> StateRepository::load_state() {
  auto conn = database::ConnectionFactory::acquire_connection().value();
  if (!conn->is_valid()) return common::Error(common::ErrorCode::DATABASE_CONNECTION_FAILED, "Invalid");

  const char* sql = "SELECT state FROM system_state WHERE id = 'current';";
  sqlite3_stmt* stmt = nullptr;
  sqlite3_prepare_v2(conn->get(), sql, -1, &stmt, nullptr);

  std::string result;
  if (sqlite3_step(stmt) == SQLITE_ROW) {
    const char* val = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 0));
    result = val ? val : "unknown";
  } else {
    result = "initializing";
  }
  sqlite3_finalize(stmt);
  return result;
}

} // namespace repositories
