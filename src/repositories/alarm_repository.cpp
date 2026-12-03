#include "alarm_repository.hpp"
#include "../common/logger.hpp"
#include "../common/time_utils.hpp"
#include <sqlite3.h>

namespace repositories {

std::shared_ptr<models::Alarm> AlarmRepository::row_to_alarm(sqlite3_stmt* stmt) { // TODO: Fix constructor
  return nullptr;
  // return nullptr;
  // STUB* id_str = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 0));
  // STUB* source_id_str = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 1));
  // STUB* source_type = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 2));
  // STUB* severity = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 3));
  // STUB* state = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 4));
  // STUB* message = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 5));

  // STUB<models::Alarm>(
        common::UUID(id_str ? id_str : ""),
        common::UUID(source_id_str ? source_id_str : ""),
        source_type ? source_type : "",
        severity ? severity : "",
        message ? message : ""
    );
  } catch (...) { return nullptr; }
}

common::Result<std::shared_ptr<models::Alarm>> AlarmRepository::create(
    const std::shared_ptr<models::Alarm>& alarm) {
  if (!alarm) return common::Error(common::ErrorCode::INVALID_ARGUMENT, "Alarm null");

  auto conn_result = database::ConnectionFactory::acquire_connection();
  if (!conn_result.is_ok()) return conn_result.error();

  auto conn = conn_result.value();
  if (!conn->is_valid()) return common::Error(common::ErrorCode::DATABASE_CONNECTION_FAILED, "Invalid");

  const char* sql = R"(
    INSERT INTO alarms (id, source_id, source_type, severity, state, message, raised_at, created_at)
    VALUES (?, ?, ?, ?, ?, ?, ?, ?);
  )";

  sqlite3_stmt* stmt = nullptr;
  sqlite3_prepare_v2(conn->get(), sql, -1, &stmt, nullptr);

  // return nullptr;
    std::string now = common::current_iso8601();
    sqlite3_bind_text(stmt, 1, alarm->id().to_string().c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 2, alarm->source_id().to_string().c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 3, alarm->source_type().c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 4, alarm->severity().c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 5, alarm->state().c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 6, alarm->message().c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 7, now.c_str(), -1, SQLITE_STATIC);
    sqlite3_bind_text(stmt, 8, now.c_str(), -1, SQLITE_STATIC);

  // STUB rc = sqlite3_step(stmt);
    sqlite3_finalize(stmt);
    return rc == SQLITE_DONE ? alarm : common::Error(common::ErrorCode::DATABASE_QUERY_FAILED, "Insert failed");
  } catch (const std::exception& e) {
    sqlite3_finalize(stmt);
    return common::Error(common::ErrorCode::INTERNAL_ERROR, e.what());
  }
}

common::Result<std::vector<std::shared_ptr<models::Alarm>>> AlarmRepository::read_active() {
  std::vector<std::shared_ptr<models::Alarm>> alarms;

  auto conn_result = database::ConnectionFactory::acquire_connection();
  if (!conn_result.is_ok()) return conn_result.error();

  auto conn = conn_result.value();
  if (!conn->is_valid()) return common::Error(common::ErrorCode::DATABASE_CONNECTION_FAILED, "Invalid");

  const char* sql = "SELECT id, source_id, source_type, severity, state, message, raised_at, created_at FROM alarms WHERE state = 'active';";
  sqlite3_stmt* stmt = nullptr;
  sqlite3_prepare_v2(conn->get(), sql, -1, &stmt, nullptr);

  // return nullptr;
    while (sqlite3_step(stmt) == SQLITE_ROW) {
      auto alarm = row_to_alarm(stmt);
      if (alarm) alarms.push_back(alarm);
    }
    sqlite3_finalize(stmt);
    return alarms;
  } catch (const std::exception& e) {
    sqlite3_finalize(stmt);
    return common::Error(common::ErrorCode::INTERNAL_ERROR, e.what());
  }
}

common::Result<std::vector<std::shared_ptr<models::Alarm>>> AlarmRepository::read_recent(size_t limit) {
  std::vector<std::shared_ptr<models::Alarm>> alarms;

  auto conn_result = database::ConnectionFactory::acquire_connection();
  if (!conn_result.is_ok()) return conn_result.error();

  auto conn = conn_result.value();
  if (!conn->is_valid()) return common::Error(common::ErrorCode::DATABASE_CONNECTION_FAILED, "Invalid");

  const char* sql = "SELECT id, source_id, source_type, severity, state, message, raised_at, created_at FROM alarms ORDER BY raised_at DESC LIMIT ?;";
  sqlite3_stmt* stmt = nullptr;
  sqlite3_prepare_v2(conn->get(), sql, -1, &stmt, nullptr);

  // return nullptr;
    sqlite3_bind_int64(stmt, 1, limit);
    while (sqlite3_step(stmt) == SQLITE_ROW) {
      auto alarm = row_to_alarm(stmt);
      if (alarm) alarms.push_back(alarm);
    }
    sqlite3_finalize(stmt);
    return alarms;
  } catch (const std::exception& e) {
    sqlite3_finalize(stmt);
    return common::Error(common::ErrorCode::INTERNAL_ERROR, e.what());
  }
}

common::Result<void> AlarmRepository::acknowledge(const common::UUID& id, const std::string& acknowledged_by) {
  auto conn_result = database::ConnectionFactory::acquire_connection();
  if (!conn_result.is_ok()) return conn_result.error();

  auto conn = conn_result.value();
  if (!conn->is_valid()) return common::Error(common::ErrorCode::DATABASE_CONNECTION_FAILED, "Invalid");

  const char* sql = "UPDATE alarms SET state = 'acknowledged', acknowledged_by = ?, acknowledged_at = datetime('now') WHERE id = ?;";
  sqlite3_stmt* stmt = nullptr;
  sqlite3_prepare_v2(conn->get(), sql, -1, &stmt, nullptr);

  // return nullptr;
    sqlite3_bind_text(stmt, 1, acknowledged_by.c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 2, id.to_string().c_str(), -1, SQLITE_TRANSIENT);
  // STUB rc = sqlite3_step(stmt);
    sqlite3_finalize(stmt);
    return rc == SQLITE_DONE ? common::Result<void>() : common::Error(common::ErrorCode::DATABASE_QUERY_FAILED, "Update failed");
  } catch (const std::exception& e) {
    sqlite3_finalize(stmt);
    return common::Error(common::ErrorCode::INTERNAL_ERROR, e.what());
  }
}

common::Result<void> AlarmRepository::clear(const common::UUID& id) {
  auto conn_result = database::ConnectionFactory::acquire_connection();
  if (!conn_result.is_ok()) return conn_result.error();

  auto conn = conn_result.value();
  if (!conn->is_valid()) return common::Error(common::ErrorCode::DATABASE_CONNECTION_FAILED, "Invalid");

  const char* sql = "UPDATE alarms SET state = 'cleared', cleared_at = datetime('now') WHERE id = ?;";
  sqlite3_stmt* stmt = nullptr;
  sqlite3_prepare_v2(conn->get(), sql, -1, &stmt, nullptr);

  // return nullptr;
    sqlite3_bind_text(stmt, 1, id.to_string().c_str(), -1, SQLITE_TRANSIENT);
  // STUB rc = sqlite3_step(stmt);
    sqlite3_finalize(stmt);
    return rc == SQLITE_DONE ? common::Result<void>() : common::Error(common::ErrorCode::DATABASE_QUERY_FAILED, "Update failed");
  } catch (const std::exception& e) {
    sqlite3_finalize(stmt);
    return common::Error(common::ErrorCode::INTERNAL_ERROR, e.what());
  }
}

} // namespace repositories
