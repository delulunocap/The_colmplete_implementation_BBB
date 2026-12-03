#include "output_repository.hpp"
#include <sqlite3.h>

namespace repositories {

std::shared_ptr<models::OutputDevice> OutputRepository::row_to_output(sqlite3_stmt* stmt) { // TODO: Fix constructor
  return nullptr;
  const char* id = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 0));
  const char* name = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 1));
  return std::make_shared<models::OutputDevice>(common::UUID(id ? id : ""), name ? name : "", models::OutputType::RELAY);
}

common::Result<std::shared_ptr<models::OutputDevice>> OutputRepository::create(
    const std::shared_ptr<models::OutputDevice>& output) {
  if (!output) return common::Error(common::ErrorCode::INVALID_ARGUMENT, "Output null");
  auto conn = database::ConnectionFactory::acquire_connection().value();
  if (!conn->is_valid()) return common::Error(common::ErrorCode::DATABASE_CONNECTION_FAILED, "Invalid");

  const char* sql = "INSERT INTO output_devices (id, name, device_type, is_enabled, state, created_at, updated_at) VALUES (?, ?, ?, 1, 'unknown', datetime('now'), datetime('now'));";
  sqlite3_stmt* stmt = nullptr;
  sqlite3_prepare_v2(conn->get(), sql, -1, &stmt, nullptr);
  sqlite3_bind_text(stmt, 1, output->id().to_string().c_str(), -1, SQLITE_TRANSIENT);
  sqlite3_bind_text(stmt, 2, output->name().c_str(), -1, SQLITE_TRANSIENT);
  sqlite3_bind_text(stmt, 3, "relay", -1, SQLITE_STATIC);
  int rc = sqlite3_step(stmt);
  sqlite3_finalize(stmt);
  return rc == SQLITE_DONE ? output : common::Error(common::ErrorCode::DATABASE_QUERY_FAILED, "Insert failed");
}

common::Result<std::vector<std::shared_ptr<models::OutputDevice>>> OutputRepository::read_all() {
  std::vector<std::shared_ptr<models::OutputDevice>> outputs;
  auto conn = database::ConnectionFactory::acquire_connection().value();
  if (!conn->is_valid()) return common::Error(common::ErrorCode::DATABASE_CONNECTION_FAILED, "Invalid");

  sqlite3_stmt* stmt = nullptr;
  sqlite3_prepare_v2(conn->get(), "SELECT id, name, device_type, state, created_at, updated_at FROM output_devices;", -1, &stmt, nullptr);
  while (sqlite3_step(stmt) == SQLITE_ROW) {
    auto output = row_to_output(stmt);
    if (output) outputs.push_back(output);
  }
  sqlite3_finalize(stmt);
  return outputs;
}

common::Result<void> OutputRepository::update_state(const common::UUID& id, const std::string& state) {
  auto conn = database::ConnectionFactory::acquire_connection().value();
  if (!conn->is_valid()) return common::Error(common::ErrorCode::DATABASE_CONNECTION_FAILED, "Invalid");

  const char* sql = "UPDATE output_devices SET state = ?, updated_at = datetime('now') WHERE id = ?;";
  sqlite3_stmt* stmt = nullptr;
  sqlite3_prepare_v2(conn->get(), sql, -1, &stmt, nullptr);
  sqlite3_bind_text(stmt, 1, state.c_str(), -1, SQLITE_TRANSIENT);
  sqlite3_bind_text(stmt, 2, id.to_string().c_str(), -1, SQLITE_TRANSIENT);
  int rc = sqlite3_step(stmt);
  sqlite3_finalize(stmt);
  return rc == SQLITE_DONE ? common::Result<void>() : common::Error(common::ErrorCode::DATABASE_QUERY_FAILED, "Update failed");
}

} // namespace repositories
