#include "output_repository.hpp"
#include "../common/logger.hpp"
#include "../common/time_utils.hpp"
#include <sqlite3.h>

namespace repositories {

std::shared_ptr<models::OutputDevice> OutputRepository::row_to_output(sqlite3_stmt* stmt) {
  if (!stmt) return nullptr;
  try {
    const char* id_str = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 0));
    const char* name = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 1));
    int type_int = sqlite3_column_int(stmt, 2);
    int enabled = sqlite3_column_int(stmt, 3);
    int state_int = sqlite3_column_int(stmt, 4);
    int safe_state_int = sqlite3_column_int(stmt, 5);

    auto output = std::make_shared<models::OutputDevice>(
        common::UUID(id_str ? id_str : ""),
        name ? name : "",
        static_cast<models::OutputType>(type_int % 6),
        enabled != 0,
        static_cast<models::OutputState>(state_int % 5),
        static_cast<models::OutputState>(safe_state_int % 5)
    );
    return output;
  } catch (const std::exception& e) {
    common::Logger::error("Failed to convert row to output: %s", e.what());
    return nullptr;
  }
}

common::Result<std::shared_ptr<models::OutputDevice>> OutputRepository::create(
    const std::shared_ptr<models::OutputDevice>& output) {
  if (!output) {
    return common::Error(common::ErrorCode::INVALID_ARGUMENT, "Output device cannot be null");
  }

  sqlite3_stmt* stmt = nullptr;
  try {
    auto conn_result = database::ConnectionFactory::acquire_connection();
    if (!conn_result.is_ok()) return conn_result.error();

    auto conn = conn_result.value();
    if (!conn->is_valid()) {
      return common::Error(common::ErrorCode::DATABASE_CONNECTION_FAILED, "Invalid connection");
    }

    const char* sql = "INSERT INTO output_devices (id, name, type, enabled, state, safe_state, created_at, updated_at) VALUES (?, ?, ?, ?, ?, ?, ?, ?);";
    int rc = sqlite3_prepare_v2(conn->get(), sql, -1, &stmt, nullptr);

    if (rc != SQLITE_OK) {
      return common::Error(common::ErrorCode::DATABASE_QUERY_FAILED, "Failed to prepare");
    }

    std::string id_str = output->id().to_string();
    std::string now = common::current_iso8601();

    sqlite3_bind_text(stmt, 1, id_str.c_str(), -1, SQLITE_STATIC);
    sqlite3_bind_text(stmt, 2, output->name().c_str(), -1, SQLITE_STATIC);
    sqlite3_bind_int(stmt, 3, static_cast<int>(output->type()));
    sqlite3_bind_int(stmt, 4, output->enabled() ? 1 : 0);
    sqlite3_bind_int(stmt, 5, static_cast<int>(output->state()));
    sqlite3_bind_int(stmt, 6, static_cast<int>(output->safe_state()));
    sqlite3_bind_text(stmt, 7, now.c_str(), -1, SQLITE_STATIC);
    sqlite3_bind_text(stmt, 8, now.c_str(), -1, SQLITE_STATIC);

    rc = sqlite3_step(stmt);
    sqlite3_finalize(stmt);

    if (rc != SQLITE_DONE) {
      return common::Error(common::ErrorCode::DATABASE_QUERY_FAILED, "Failed to create output");
    }

    common::Logger::info("Output device created: %s", id_str.c_str());
    return output;
  } catch (const std::exception& e) {
    if (stmt) sqlite3_finalize(stmt);
    common::Logger::error("Create output failed: %s", e.what());
    return common::Error(common::ErrorCode::INTERNAL_ERROR, e.what());
  }
}

common::Result<std::shared_ptr<models::OutputDevice>> OutputRepository::read(
    const common::UUID& id) {
  try {
    auto conn_result = database::ConnectionFactory::acquire_connection();
    if (!conn_result.is_ok()) return conn_result.error();

    auto conn = conn_result.value();
    if (!conn->is_valid()) {
      return common::Error(common::ErrorCode::DATABASE_CONNECTION_FAILED, "Invalid connection");
    }

    const char* sql = "SELECT id, name, type, enabled, state, safe_state, created_at, updated_at FROM output_devices WHERE id = ?;";
    sqlite3_stmt* stmt = nullptr;
    int rc = sqlite3_prepare_v2(conn->get(), sql, -1, &stmt, nullptr);

    if (rc != SQLITE_OK) {
      return common::Error(common::ErrorCode::DATABASE_QUERY_FAILED, "Failed to prepare");
    }

    std::string id_str = id.to_string();
    sqlite3_bind_text(stmt, 1, id_str.c_str(), -1, SQLITE_STATIC);

    if (sqlite3_step(stmt) == SQLITE_ROW) {
      auto output = row_to_output(stmt);
      sqlite3_finalize(stmt);
      if (output) return output;
      return common::Error(common::ErrorCode::NOT_FOUND, "Output not found");
    }

    sqlite3_finalize(stmt);
    return common::Error(common::ErrorCode::NOT_FOUND, "Output not found");
  } catch (const std::exception& e) {
    common::Logger::error("Read output failed: %s", e.what());
    return common::Error(common::ErrorCode::INTERNAL_ERROR, e.what());
  }
}

common::Result<std::vector<std::shared_ptr<models::OutputDevice>>> OutputRepository::read_all() {
  std::vector<std::shared_ptr<models::OutputDevice>> outputs;
  try {
    auto conn_result = database::ConnectionFactory::acquire_connection();
    if (!conn_result.is_ok()) return conn_result.error();

    auto conn = conn_result.value();
    if (!conn->is_valid()) {
      return common::Error(common::ErrorCode::DATABASE_CONNECTION_FAILED, "Invalid connection");
    }

    const char* sql = "SELECT id, name, type, enabled, state, safe_state, created_at, updated_at FROM output_devices ORDER BY name;";
    sqlite3_stmt* stmt = nullptr;
    int rc = sqlite3_prepare_v2(conn->get(), sql, -1, &stmt, nullptr);

    if (rc != SQLITE_OK) {
      return common::Error(common::ErrorCode::DATABASE_QUERY_FAILED, "Failed to prepare");
    }

    while (sqlite3_step(stmt) == SQLITE_ROW) {
      auto output = row_to_output(stmt);
      if (output) outputs.push_back(output);
    }

    sqlite3_finalize(stmt);
    return outputs;
  } catch (const std::exception& e) {
    common::Logger::error("Read all outputs failed: %s", e.what());
    return common::Error(common::ErrorCode::INTERNAL_ERROR, e.what());
  }
}

common::Result<std::vector<std::shared_ptr<models::OutputDevice>>> OutputRepository::read_enabled_only() {
  std::vector<std::shared_ptr<models::OutputDevice>> outputs;
  try {
    auto conn_result = database::ConnectionFactory::acquire_connection();
    if (!conn_result.is_ok()) return conn_result.error();

    auto conn = conn_result.value();
    if (!conn->is_valid()) {
      return common::Error(common::ErrorCode::DATABASE_CONNECTION_FAILED, "Invalid connection");
    }

    const char* sql = "SELECT id, name, type, enabled, state, safe_state, created_at, updated_at FROM output_devices WHERE enabled = 1 ORDER BY name;";
    sqlite3_stmt* stmt = nullptr;
    int rc = sqlite3_prepare_v2(conn->get(), sql, -1, &stmt, nullptr);

    if (rc != SQLITE_OK) {
      return common::Error(common::ErrorCode::DATABASE_QUERY_FAILED, "Failed to prepare");
    }

    while (sqlite3_step(stmt) == SQLITE_ROW) {
      auto output = row_to_output(stmt);
      if (output) outputs.push_back(output);
    }

    sqlite3_finalize(stmt);
    return outputs;
  } catch (const std::exception& e) {
    common::Logger::error("Read enabled outputs failed: %s", e.what());
    return common::Error(common::ErrorCode::INTERNAL_ERROR, e.what());
  }
}

common::Result<void> OutputRepository::update(
    const std::shared_ptr<models::OutputDevice>& output) {
  if (!output) {
    return common::Error(common::ErrorCode::INVALID_ARGUMENT, "Output device cannot be null");
  }

  sqlite3_stmt* stmt = nullptr;
  try {
    auto conn_result = database::ConnectionFactory::acquire_connection();
    if (!conn_result.is_ok()) return conn_result.error();

    auto conn = conn_result.value();
    if (!conn->is_valid()) {
      return common::Error(common::ErrorCode::DATABASE_CONNECTION_FAILED, "Invalid connection");
    }

    const char* sql = "UPDATE output_devices SET name = ?, type = ?, enabled = ?, state = ?, safe_state = ?, updated_at = ? WHERE id = ?;";
    int rc = sqlite3_prepare_v2(conn->get(), sql, -1, &stmt, nullptr);

    if (rc != SQLITE_OK) {
      return common::Error(common::ErrorCode::DATABASE_QUERY_FAILED, "Failed to prepare");
    }

    std::string id_str = output->id().to_string();
    std::string now = common::current_iso8601();

    sqlite3_bind_text(stmt, 1, output->name().c_str(), -1, SQLITE_STATIC);
    sqlite3_bind_int(stmt, 2, static_cast<int>(output->type()));
    sqlite3_bind_int(stmt, 3, output->enabled() ? 1 : 0);
    sqlite3_bind_int(stmt, 4, static_cast<int>(output->state()));
    sqlite3_bind_int(stmt, 5, static_cast<int>(output->safe_state()));
    sqlite3_bind_text(stmt, 6, now.c_str(), -1, SQLITE_STATIC);
    sqlite3_bind_text(stmt, 7, id_str.c_str(), -1, SQLITE_STATIC);

    rc = sqlite3_step(stmt);
    sqlite3_finalize(stmt);

    if (rc != SQLITE_DONE) {
      return common::Error(common::ErrorCode::DATABASE_QUERY_FAILED, "Failed to update output");
    }

    common::Logger::info("Output device updated: %s", id_str.c_str());
    return common::Result<void>();
  } catch (const std::exception& e) {
    if (stmt) sqlite3_finalize(stmt);
    common::Logger::error("Update output failed: %s", e.what());
    return common::Error(common::ErrorCode::INTERNAL_ERROR, e.what());
  }
}

common::Result<void> OutputRepository::delete_output(const common::UUID& id) {
  sqlite3_stmt* stmt = nullptr;
  try {
    auto conn_result = database::ConnectionFactory::acquire_connection();
    if (!conn_result.is_ok()) return conn_result.error();

    auto conn = conn_result.value();
    if (!conn->is_valid()) {
      return common::Error(common::ErrorCode::DATABASE_CONNECTION_FAILED, "Invalid connection");
    }

    const char* sql = "DELETE FROM output_devices WHERE id = ?;";
    int rc = sqlite3_prepare_v2(conn->get(), sql, -1, &stmt, nullptr);

    if (rc != SQLITE_OK) {
      return common::Error(common::ErrorCode::DATABASE_QUERY_FAILED, "Failed to prepare");
    }

    std::string id_str = id.to_string();
    sqlite3_bind_text(stmt, 1, id_str.c_str(), -1, SQLITE_STATIC);

    rc = sqlite3_step(stmt);
    sqlite3_finalize(stmt);

    if (rc != SQLITE_DONE) {
      return common::Error(common::ErrorCode::DATABASE_QUERY_FAILED, "Failed to delete output");
    }

    common::Logger::info("Output device deleted: %s", id_str.c_str());
    return common::Result<void>();
  } catch (const std::exception& e) {
    if (stmt) sqlite3_finalize(stmt);
    common::Logger::error("Delete output failed: %s", e.what());
    return common::Error(common::ErrorCode::INTERNAL_ERROR, e.what());
  }
}

common::Result<std::vector<std::shared_ptr<models::OutputDevice>>> OutputRepository::query_by_type(
    models::OutputType type) {
  std::vector<std::shared_ptr<models::OutputDevice>> outputs;
  try {
    auto conn_result = database::ConnectionFactory::acquire_connection();
    if (!conn_result.is_ok()) return conn_result.error();

    auto conn = conn_result.value();
    if (!conn->is_valid()) {
      return common::Error(common::ErrorCode::DATABASE_CONNECTION_FAILED, "Invalid connection");
    }

    const char* sql = "SELECT id, name, type, enabled, state, safe_state, created_at, updated_at FROM output_devices WHERE type = ? ORDER BY name;";
    sqlite3_stmt* stmt = nullptr;
    int rc = sqlite3_prepare_v2(conn->get(), sql, -1, &stmt, nullptr);

    if (rc != SQLITE_OK) {
      return common::Error(common::ErrorCode::DATABASE_QUERY_FAILED, "Failed to prepare");
    }

    sqlite3_bind_int(stmt, 1, static_cast<int>(type));

    while (sqlite3_step(stmt) == SQLITE_ROW) {
      auto output = row_to_output(stmt);
      if (output) outputs.push_back(output);
    }

    sqlite3_finalize(stmt);
    return outputs;
  } catch (const std::exception& e) {
    common::Logger::error("Query outputs by type failed: %s", e.what());
    return common::Error(common::ErrorCode::INTERNAL_ERROR, e.what());
  }
}

} // namespace repositories
