#include "rule_repository.hpp"
#include "../common/logger.hpp"
#include <sqlite3.h>

namespace repositories {

common::Result<std::shared_ptr<models::Rule>> RuleRepository::create(
    const std::shared_ptr<models::Rule>& rule) {
  if (!rule) return common::Error(common::ErrorCode::INVALID_ARGUMENT, "Rule null");
  
  auto conn = database::ConnectionFactory::acquire_connection().value();
  if (!conn->is_valid()) return common::Error(common::ErrorCode::DATABASE_CONNECTION_FAILED, "Invalid");

  const char* sql = R"(
    INSERT INTO rules (id, sensor_id, operator, threshold_value, is_enabled, created_at, updated_at)
    VALUES (?, ?, ?, ?, 1, datetime('now'), datetime('now'));
  )";

  sqlite3_stmt* stmt = nullptr;
  sqlite3_prepare_v2(conn->get(), sql, -1, &stmt, nullptr);
  sqlite3_bind_text(stmt, 1, rule->id().to_string().c_str(), -1, SQLITE_TRANSIENT);
  sqlite3_bind_text(stmt, 2, "", -1, SQLITE_STATIC);
  sqlite3_bind_text(stmt, 3, "gt", -1, SQLITE_STATIC);
  sqlite3_bind_double(stmt, 4, 0.0);

  int rc = sqlite3_step(stmt);
  sqlite3_finalize(stmt);
  common::Logger::info("Rule created: %s", rule->id().to_string().c_str());
  return rc == SQLITE_DONE ? rule : common::Error(common::ErrorCode::DATABASE_QUERY_FAILED, "Insert failed");
}

common::Result<std::vector<std::shared_ptr<models::Rule>>> RuleRepository::read_all() {
  std::vector<std::shared_ptr<models::Rule>> rules;
  
  auto conn = database::ConnectionFactory::acquire_connection().value();
  if (!conn->is_valid()) return common::Error(common::ErrorCode::DATABASE_CONNECTION_FAILED, "Invalid");

  const char* sql = "SELECT id, name, sensor_id, operator, threshold_value, is_enabled FROM rules ORDER BY created_at;";
  sqlite3_stmt* stmt = nullptr;
  sqlite3_prepare_v2(conn->get(), sql, -1, &stmt, nullptr);

  while (sqlite3_step(stmt) == SQLITE_ROW) {
    // TODO: Convert to Rule object
  }
  sqlite3_finalize(stmt);
  return rules;
}

common::Result<void> RuleRepository::update(const std::shared_ptr<models::Rule>& rule) {
  if (!rule) return common::Error(common::ErrorCode::INVALID_ARGUMENT, "Rule null");
  
  auto conn = database::ConnectionFactory::acquire_connection().value();
  if (!conn->is_valid()) return common::Error(common::ErrorCode::DATABASE_CONNECTION_FAILED, "Invalid");

  const char* sql = "UPDATE rules SET is_enabled = ?, updated_at = datetime('now') WHERE id = ?;";
  sqlite3_stmt* stmt = nullptr;
  sqlite3_prepare_v2(conn->get(), sql, -1, &stmt, nullptr);
  sqlite3_bind_int(stmt, 1, 1);
  sqlite3_bind_text(stmt, 2, rule->id().to_string().c_str(), -1, SQLITE_TRANSIENT);

  int rc = sqlite3_step(stmt);
  sqlite3_finalize(stmt);
  return rc == SQLITE_DONE ? common::Result<void>() : common::Error(common::ErrorCode::DATABASE_QUERY_FAILED, "Update failed");
}

} // namespace repositories
