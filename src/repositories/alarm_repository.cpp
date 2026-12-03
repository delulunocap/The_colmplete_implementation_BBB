#include "alarm_repository.hpp"
#include "../common/logger.hpp"
#include "../common/time_utils.hpp"
#include <sqlite3.h>

namespace repositories {

static inline std::string enum_source_type_to_string(models::AlarmSourceType type) {
  switch (type) {
    case models::AlarmSourceType::SENSOR: return "SENSOR";
    case models::AlarmSourceType::OUTPUT: return "OUTPUT";
    case models::AlarmSourceType::SYSTEM: return "SYSTEM";
    case models::AlarmSourceType::COMMUNICATION: return "COMMUNICATION";
    case models::AlarmSourceType::RESOURCE: return "RESOURCE";
    default: return "UNKNOWN";
  }
}

static inline models::AlarmSourceType string_to_enum_source_type(const std::string& str) {
  if (str == "SENSOR") return models::AlarmSourceType::SENSOR;
  if (str == "OUTPUT") return models::AlarmSourceType::OUTPUT;
  if (str == "COMMUNICATION") return models::AlarmSourceType::COMMUNICATION;
  if (str == "RESOURCE") return models::AlarmSourceType::RESOURCE;
  return models::AlarmSourceType::SYSTEM;
}

static inline std::string enum_severity_to_string(models::AlarmSeverity sev) {
  switch (sev) {
    case models::AlarmSeverity::CRITICAL: return "CRITICAL";
    case models::AlarmSeverity::WARNING: return "WARNING";
    case models::AlarmSeverity::INFO: return "INFO";
    default: return "INFO";
  }
}

static inline models::AlarmSeverity string_to_enum_severity(const std::string& str) {
  if (str == "CRITICAL") return models::AlarmSeverity::CRITICAL;
  if (str == "WARNING") return models::AlarmSeverity::WARNING;
  return models::AlarmSeverity::INFO;
}

static inline std::string enum_state_to_string(models::AlarmState state) {
  switch (state) {
    case models::AlarmState::ACTIVE: return "ACTIVE";
    case models::AlarmState::ACKNOWLEDGED: return "ACKNOWLEDGED";
    case models::AlarmState::CLEARED: return "CLEARED";
    default: return "ACTIVE";
  }
}

static inline models::AlarmState string_to_enum_state(const std::string& str) {
  if (str == "ACKNOWLEDGED") return models::AlarmState::ACKNOWLEDGED;
  if (str == "CLEARED") return models::AlarmState::CLEARED;
  return models::AlarmState::ACTIVE;
}

std::shared_ptr<models::Alarm> AlarmRepository::row_to_alarm(sqlite3_stmt* stmt) {
  if (!stmt) return nullptr;
  try {
    const char* id_str = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 0));
    const char* source_id_str = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 1));
    const char* source_type_str = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 2));
    const char* severity_str = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 3));
    const char* state_str = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 4));
    const char* message = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 5));

    models::AlarmSourceType source_type = models::AlarmSourceType::SYSTEM;
    if (source_type_str) {
      source_type = string_to_enum_source_type(source_type_str);
    }

    models::AlarmSeverity severity = models::AlarmSeverity::INFO;
    if (severity_str) {
      severity = string_to_enum_severity(severity_str);
    }

    models::AlarmState state = models::AlarmState::ACTIVE;
    if (state_str) {
      state = string_to_enum_state(state_str);
    }

    auto alarm = std::make_shared<models::Alarm>(
        common::UUID(id_str ? id_str : ""),
        common::UUID(source_id_str ? source_id_str : ""),
        source_type,
        severity,
        state,
        message ? message : ""
    );
    return alarm;
  } catch (const std::exception& e) {
    common::Logger::error("Failed to convert row to alarm: %s", e.what());
    return nullptr;
  }
}

common::Result<std::shared_ptr<models::Alarm>> AlarmRepository::create(
    const std::shared_ptr<models::Alarm>& alarm) {
  if (!alarm) {
    return common::Error(common::ErrorCode::INVALID_ARGUMENT, "Alarm cannot be null");
  }

  sqlite3_stmt* stmt = nullptr;
  try {
    auto conn_result = database::ConnectionFactory::acquire_connection();
    if (!conn_result.is_ok()) return conn_result.error();

    auto conn = conn_result.value();
    if (!conn->is_valid()) {
      return common::Error(common::ErrorCode::DATABASE_CONNECTION_FAILED, "Invalid connection");
    }

    const char* sql = "INSERT INTO alarms (id, source_id, source_type, severity, state, message, raised_at, created_at) VALUES (?, ?, ?, ?, ?, ?, ?, ?);";
    int rc = sqlite3_prepare_v2(conn->get(), sql, -1, &stmt, nullptr);

    if (rc != SQLITE_OK) {
      return common::Error(common::ErrorCode::DATABASE_QUERY_FAILED, "Failed to prepare");
    }

    std::string id_str = alarm->id().to_string();
    std::string source_id_str = alarm->source_id().to_string();
    std::string source_type_str = enum_source_type_to_string(alarm->source_type());
    std::string severity_str = enum_severity_to_string(alarm->severity());
    std::string state_str = enum_state_to_string(alarm->state());
    std::string now = common::current_iso8601();

    sqlite3_bind_text(stmt, 1, id_str.c_str(), -1, SQLITE_STATIC);
    sqlite3_bind_text(stmt, 2, source_id_str.c_str(), -1, SQLITE_STATIC);
    sqlite3_bind_text(stmt, 3, source_type_str.c_str(), -1, SQLITE_STATIC);
    sqlite3_bind_text(stmt, 4, severity_str.c_str(), -1, SQLITE_STATIC);
    sqlite3_bind_text(stmt, 5, state_str.c_str(), -1, SQLITE_STATIC);
    sqlite3_bind_text(stmt, 6, alarm->message().c_str(), -1, SQLITE_STATIC);
    sqlite3_bind_text(stmt, 7, now.c_str(), -1, SQLITE_STATIC);
    sqlite3_bind_text(stmt, 8, now.c_str(), -1, SQLITE_STATIC);

    rc = sqlite3_step(stmt);
    sqlite3_finalize(stmt);

    if (rc != SQLITE_DONE) {
      return common::Error(common::ErrorCode::DATABASE_QUERY_FAILED, "Failed to create alarm");
    }

    common::Logger::info("Alarm created: %s", id_str.c_str());
    return alarm;
  } catch (const std::exception& e) {
    if (stmt) sqlite3_finalize(stmt);
    common::Logger::error("Create alarm failed: %s", e.what());
    return common::Error(common::ErrorCode::INTERNAL_ERROR, e.what());
  }
}

common::Result<std::shared_ptr<models::Alarm>> AlarmRepository::read(
    const common::UUID& id) {
  try {
    auto conn_result = database::ConnectionFactory::acquire_connection();
    if (!conn_result.is_ok()) return conn_result.error();

    auto conn = conn_result.value();
    if (!conn->is_valid()) {
      return common::Error(common::ErrorCode::DATABASE_CONNECTION_FAILED, "Invalid connection");
    }

    const char* sql = "SELECT id, source_id, source_type, severity, state, message, raised_at, created_at FROM alarms WHERE id = ?;";
    sqlite3_stmt* stmt = nullptr;
    int rc = sqlite3_prepare_v2(conn->get(), sql, -1, &stmt, nullptr);

    if (rc != SQLITE_OK) {
      return common::Error(common::ErrorCode::DATABASE_QUERY_FAILED, "Failed to prepare");
    }

    std::string id_str = id.to_string();
    sqlite3_bind_text(stmt, 1, id_str.c_str(), -1, SQLITE_STATIC);

    if (sqlite3_step(stmt) == SQLITE_ROW) {
      auto alarm = row_to_alarm(stmt);
      sqlite3_finalize(stmt);
      if (alarm) return alarm;
      return common::Error(common::ErrorCode::NOT_FOUND, "Alarm not found");
    }

    sqlite3_finalize(stmt);
    return common::Error(common::ErrorCode::NOT_FOUND, "Alarm not found");
  } catch (const std::exception& e) {
    common::Logger::error("Read alarm failed: %s", e.what());
    return common::Error(common::ErrorCode::INTERNAL_ERROR, e.what());
  }
}

common::Result<std::vector<std::shared_ptr<models::Alarm>>> AlarmRepository::read_by_state(
    models::AlarmState state, int limit, int offset) {
  std::vector<std::shared_ptr<models::Alarm>> alarms;
  try {
    auto conn_result = database::ConnectionFactory::acquire_connection();
    if (!conn_result.is_ok()) return conn_result.error();

    auto conn = conn_result.value();
    if (!conn->is_valid()) {
      return common::Error(common::ErrorCode::DATABASE_CONNECTION_FAILED, "Invalid connection");
    }

    std::string state_str = enum_state_to_string(state);
    const char* sql = "SELECT id, source_id, source_type, severity, state, message, raised_at, created_at FROM alarms WHERE state = ? ORDER BY created_at DESC LIMIT ? OFFSET ?;";
    sqlite3_stmt* stmt = nullptr;
    int rc = sqlite3_prepare_v2(conn->get(), sql, -1, &stmt, nullptr);

    if (rc != SQLITE_OK) {
      return common::Error(common::ErrorCode::DATABASE_QUERY_FAILED, "Failed to prepare");
    }

    sqlite3_bind_text(stmt, 1, state_str.c_str(), -1, SQLITE_STATIC);
    sqlite3_bind_int(stmt, 2, limit);
    sqlite3_bind_int(stmt, 3, offset);

    while (sqlite3_step(stmt) == SQLITE_ROW) {
      auto alarm = row_to_alarm(stmt);
      if (alarm) alarms.push_back(alarm);
    }

    sqlite3_finalize(stmt);
    return alarms;
  } catch (const std::exception& e) {
    common::Logger::error("Read alarms by state failed: %s", e.what());
    return common::Error(common::ErrorCode::INTERNAL_ERROR, e.what());
  }
}

common::Result<std::vector<std::shared_ptr<models::Alarm>>> AlarmRepository::read_active() {
  return read_by_state(models::AlarmState::ACTIVE, 100, 0);
}

common::Result<std::vector<std::shared_ptr<models::Alarm>>> AlarmRepository::read_by_severity(
    models::AlarmSeverity severity, int limit) {
  std::vector<std::shared_ptr<models::Alarm>> alarms;
  try {
    auto conn_result = database::ConnectionFactory::acquire_connection();
    if (!conn_result.is_ok()) return conn_result.error();

    auto conn = conn_result.value();
    if (!conn->is_valid()) {
      return common::Error(common::ErrorCode::DATABASE_CONNECTION_FAILED, "Invalid connection");
    }

    std::string severity_str = enum_severity_to_string(severity);
    const char* sql = "SELECT id, source_id, source_type, severity, state, message, raised_at, created_at FROM alarms WHERE severity = ? ORDER BY created_at DESC LIMIT ?;";
    sqlite3_stmt* stmt = nullptr;
    int rc = sqlite3_prepare_v2(conn->get(), sql, -1, &stmt, nullptr);

    if (rc != SQLITE_OK) {
      return common::Error(common::ErrorCode::DATABASE_QUERY_FAILED, "Failed to prepare");
    }

    sqlite3_bind_text(stmt, 1, severity_str.c_str(), -1, SQLITE_STATIC);
    sqlite3_bind_int(stmt, 2, limit);

    while (sqlite3_step(stmt) == SQLITE_ROW) {
      auto alarm = row_to_alarm(stmt);
      if (alarm) alarms.push_back(alarm);
    }

    sqlite3_finalize(stmt);
    return alarms;
  } catch (const std::exception& e) {
    common::Logger::error("Read alarms by severity failed: %s", e.what());
    return common::Error(common::ErrorCode::INTERNAL_ERROR, e.what());
  }
}

common::Result<std::vector<std::shared_ptr<models::Alarm>>> AlarmRepository::read_history(
    const std::chrono::system_clock::time_point& from,
    const std::chrono::system_clock::time_point& to,
    int limit,
    int offset) {
  std::vector<std::shared_ptr<models::Alarm>> alarms;
  try {
    auto conn_result = database::ConnectionFactory::acquire_connection();
    if (!conn_result.is_ok()) return conn_result.error();

    auto conn = conn_result.value();
    if (!conn->is_valid()) {
      return common::Error(common::ErrorCode::DATABASE_CONNECTION_FAILED, "Invalid connection");
    }

    const char* sql = "SELECT id, source_id, source_type, severity, state, message, raised_at, created_at FROM alarms WHERE raised_at >= ? AND raised_at <= ? ORDER BY raised_at DESC LIMIT ? OFFSET ?;";
    sqlite3_stmt* stmt = nullptr;
    int rc = sqlite3_prepare_v2(conn->get(), sql, -1, &stmt, nullptr);

    if (rc != SQLITE_OK) {
      return common::Error(common::ErrorCode::DATABASE_QUERY_FAILED, "Failed to prepare");
    }

    std::string from_str = common::to_iso8601(from);
    std::string to_str = common::to_iso8601(to);

    sqlite3_bind_text(stmt, 1, from_str.c_str(), -1, SQLITE_STATIC);
    sqlite3_bind_text(stmt, 2, to_str.c_str(), -1, SQLITE_STATIC);
    sqlite3_bind_int(stmt, 3, limit);
    sqlite3_bind_int(stmt, 4, offset);

    while (sqlite3_step(stmt) == SQLITE_ROW) {
      auto alarm = row_to_alarm(stmt);
      if (alarm) alarms.push_back(alarm);
    }

    sqlite3_finalize(stmt);
    return alarms;
  } catch (const std::exception& e) {
    common::Logger::error("Read alarm history failed: %s", e.what());
    return common::Error(common::ErrorCode::INTERNAL_ERROR, e.what());
  }
}

common::Result<void> AlarmRepository::update(
    const std::shared_ptr<models::Alarm>& alarm) {
  if (!alarm) {
    return common::Error(common::ErrorCode::INVALID_ARGUMENT, "Alarm cannot be null");
  }

  sqlite3_stmt* stmt = nullptr;
  try {
    auto conn_result = database::ConnectionFactory::acquire_connection();
    if (!conn_result.is_ok()) return conn_result.error();

    auto conn = conn_result.value();
    if (!conn->is_valid()) {
      return common::Error(common::ErrorCode::DATABASE_CONNECTION_FAILED, "Invalid connection");
    }

    const char* sql = "UPDATE alarms SET severity = ?, state = ?, message = ? WHERE id = ?;";
    int rc = sqlite3_prepare_v2(conn->get(), sql, -1, &stmt, nullptr);

    if (rc != SQLITE_OK) {
      return common::Error(common::ErrorCode::DATABASE_QUERY_FAILED, "Failed to prepare");
    }

    std::string id_str = alarm->id().to_string();
    std::string severity_str = enum_severity_to_string(alarm->severity());
    std::string state_str = enum_state_to_string(alarm->state());

    sqlite3_bind_text(stmt, 1, severity_str.c_str(), -1, SQLITE_STATIC);
    sqlite3_bind_text(stmt, 2, state_str.c_str(), -1, SQLITE_STATIC);
    sqlite3_bind_text(stmt, 3, alarm->message().c_str(), -1, SQLITE_STATIC);
    sqlite3_bind_text(stmt, 4, id_str.c_str(), -1, SQLITE_STATIC);

    rc = sqlite3_step(stmt);
    sqlite3_finalize(stmt);

    if (rc != SQLITE_DONE) {
      return common::Error(common::ErrorCode::DATABASE_QUERY_FAILED, "Failed to update alarm");
    }

    common::Logger::info("Alarm updated: %s", id_str.c_str());
    return common::Result<void>();
  } catch (const std::exception& e) {
    if (stmt) sqlite3_finalize(stmt);
    common::Logger::error("Update alarm failed: %s", e.what());
    return common::Error(common::ErrorCode::INTERNAL_ERROR, e.what());
  }
}

common::Result<void> AlarmRepository::delete_older_than(
    const std::chrono::system_clock::time_point& before) {
  sqlite3_stmt* stmt = nullptr;
  try {
    auto conn_result = database::ConnectionFactory::acquire_connection();
    if (!conn_result.is_ok()) return conn_result.error();

    auto conn = conn_result.value();
    if (!conn->is_valid()) {
      return common::Error(common::ErrorCode::DATABASE_CONNECTION_FAILED, "Invalid connection");
    }

    const char* sql = "DELETE FROM alarms WHERE created_at < ?;";
    int rc = sqlite3_prepare_v2(conn->get(), sql, -1, &stmt, nullptr);

    if (rc != SQLITE_OK) {
      return common::Error(common::ErrorCode::DATABASE_QUERY_FAILED, "Failed to prepare");
    }

    std::string before_str = common::to_iso8601(before);
    sqlite3_bind_text(stmt, 1, before_str.c_str(), -1, SQLITE_STATIC);

    rc = sqlite3_step(stmt);
    sqlite3_finalize(stmt);

    if (rc != SQLITE_DONE) {
      return common::Error(common::ErrorCode::DATABASE_QUERY_FAILED, "Failed to delete old alarms");
    }

    common::Logger::info("Old alarms deleted (before %s)", before_str.c_str());
    return common::Result<void>();
  } catch (const std::exception& e) {
    if (stmt) sqlite3_finalize(stmt);
    common::Logger::error("Delete old alarms failed: %s", e.what());
    return common::Error(common::ErrorCode::INTERNAL_ERROR, e.what());
  }
}

} // namespace repositories
