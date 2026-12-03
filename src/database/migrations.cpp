#include "migrations.hpp"
#include "connection_factory.hpp"
#include "../common/logger.hpp"
#include <sqlite3.h>

namespace database {

// SQL schema (version 1)
static const char* SCHEMA_V1_SQL = R"(
CREATE TABLE IF NOT EXISTS sensors (
  id TEXT PRIMARY KEY,
  name TEXT NOT NULL,
  sensor_type TEXT NOT NULL,
  unit TEXT,
  polling_interval_ms INTEGER NOT NULL DEFAULT 1000,
  status TEXT NOT NULL DEFAULT 'unknown',
  is_active INTEGER NOT NULL DEFAULT 1,
  hal_device_address TEXT,
  calibration_offset REAL DEFAULT 0,
  created_at TEXT NOT NULL,
  updated_at TEXT NOT NULL
);

CREATE TABLE IF NOT EXISTS sensor_readings (
  id TEXT PRIMARY KEY,
  sensor_id TEXT NOT NULL,
  value REAL NOT NULL,
  unit TEXT,
  raw_value REAL,
  quality TEXT NOT NULL DEFAULT 'good',
  timestamp TEXT NOT NULL,
  created_at TEXT NOT NULL,
  FOREIGN KEY(sensor_id) REFERENCES sensors(id)
);

CREATE TABLE IF NOT EXISTS alarms (
  id TEXT PRIMARY KEY,
  source_id TEXT NOT NULL,
  source_type TEXT NOT NULL,
  severity TEXT NOT NULL,
  state TEXT NOT NULL,
  message TEXT NOT NULL,
  raised_at TEXT NOT NULL,
  acknowledged_at TEXT,
  cleared_at TEXT,
  acknowledged_by TEXT,
  created_at TEXT NOT NULL
);

CREATE TABLE IF NOT EXISTS output_devices (
  id TEXT PRIMARY KEY,
  name TEXT NOT NULL,
  device_type TEXT NOT NULL,
  is_enabled INTEGER NOT NULL DEFAULT 1,
  state TEXT NOT NULL DEFAULT 'unknown',
  connection_interface TEXT,
  safe_state TEXT DEFAULT 'off',
  hal_device_address TEXT,
  created_at TEXT NOT NULL,
  updated_at TEXT NOT NULL
);

CREATE TABLE IF NOT EXISTS rules (
  id TEXT PRIMARY KEY,
  name TEXT,
  is_enabled INTEGER NOT NULL DEFAULT 1,
  sensor_id TEXT NOT NULL,
  operator TEXT NOT NULL,
  threshold_value REAL NOT NULL,
  output_id TEXT,
  action TEXT NOT NULL,
  priority INTEGER NOT NULL DEFAULT 500,
  created_at TEXT NOT NULL,
  updated_at TEXT NOT NULL,
  FOREIGN KEY(sensor_id) REFERENCES sensors(id),
  FOREIGN KEY(output_id) REFERENCES output_devices(id)
);

CREATE TABLE IF NOT EXISTS events (
  id TEXT PRIMARY KEY,
  event_type TEXT NOT NULL,
  source TEXT NOT NULL,
  timestamp TEXT NOT NULL,
  details TEXT,
  created_at TEXT NOT NULL
);

CREATE TABLE IF NOT EXISTS configuration_settings (
  id TEXT PRIMARY KEY,
  key TEXT NOT NULL UNIQUE,
  value TEXT NOT NULL,
  updated_at TEXT NOT NULL
);

CREATE TABLE IF NOT EXISTS system_state (
  id TEXT PRIMARY KEY,
  state TEXT NOT NULL,
  cpu_percent REAL DEFAULT 0,
  memory_mb INTEGER DEFAULT 0,
  disk_percent REAL DEFAULT 0,
  event_queue_depth INTEGER DEFAULT 0,
  event_queue_max_depth INTEGER DEFAULT 10000,
  event_queue_dropped_count INTEGER DEFAULT 0,
  component_heartbeats TEXT,
  updated_at TEXT NOT NULL
);

CREATE INDEX IF NOT EXISTS idx_sensor_readings_sensor_id ON sensor_readings(sensor_id);
CREATE INDEX IF NOT EXISTS idx_sensor_readings_timestamp ON sensor_readings(timestamp);
CREATE INDEX IF NOT EXISTS idx_alarms_source_id ON alarms(source_id);
CREATE INDEX IF NOT EXISTS idx_alarms_severity ON alarms(severity);
CREATE INDEX IF NOT EXISTS idx_events_type ON events(event_type);
CREATE INDEX IF NOT EXISTS idx_events_timestamp ON events(timestamp);
CREATE INDEX IF NOT EXISTS idx_config_key ON configuration_settings(key);
)";

static const char* SCHEMA_VERSION_TABLE = R"(
CREATE TABLE IF NOT EXISTS schema_versions (
  version INTEGER PRIMARY KEY,
  name TEXT NOT NULL,
  applied_at TEXT NOT NULL
);
)";

common::Result<void> MigrationManager::ensure_schema_table() {
  auto conn_result = ConnectionFactory::acquire_connection();
  if (!conn_result.is_ok()) {
    return conn_result.error();
  }

  auto conn = conn_result.value();
  if (!conn->is_valid()) {
    return common::Error(common::ErrorCode::DATABASE_CONNECTION_FAILED,
                        "Invalid database connection");
  }

  char* err_msg = nullptr;
  int rc = sqlite3_exec(conn->get(), SCHEMA_VERSION_TABLE, nullptr, nullptr, &err_msg);

  if (rc != SQLITE_OK) {
    std::string error_msg = err_msg ? err_msg : "Unknown error";
    sqlite3_free(err_msg);
    common::Logger::error("Failed to create schema_versions table: %s", error_msg.c_str());
    return common::Error(common::ErrorCode::DATABASE_QUERY_FAILED, error_msg);
  }

  return common::Result<void>();
}

common::Result<void> MigrationManager::initialize_schema(const std::string& db_path) {
  common::Logger::info("Initializing database schema: %s", db_path.c_str());

  auto result = ensure_schema_table();
  if (!result.is_ok()) {
    return result;
  }

  auto version_result = get_schema_version();
  if (version_result.is_ok() && version_result.value() >= 1) {
    common::Logger::info("Schema v1 already applied");
    return common::Result<void>();
  }

  auto conn_result = ConnectionFactory::acquire_connection();
  if (!conn_result.is_ok()) {
    return conn_result.error();
  }

  auto conn = conn_result.value();
  if (!conn->is_valid()) {
    return common::Error(common::ErrorCode::DATABASE_CONNECTION_FAILED,
                        "Invalid database connection");
  }

  char* err_msg = nullptr;
  int rc = sqlite3_exec(conn->get(), SCHEMA_V1_SQL, nullptr, nullptr, &err_msg);

  if (rc != SQLITE_OK) {
    std::string error_msg = err_msg ? err_msg : "Unknown error";
    sqlite3_free(err_msg);
    common::Logger::error("Failed to apply schema v1: %s", error_msg.c_str());
    return common::Error(common::ErrorCode::DATABASE_QUERY_FAILED, error_msg);
  }

  std::string insert_sql = R"(
    INSERT INTO schema_versions (version, name, applied_at)
    VALUES (1, 'Initial schema', datetime('now'))
  )";

  rc = sqlite3_exec(conn->get(), insert_sql.c_str(), nullptr, nullptr, &err_msg);
  if (rc != SQLITE_OK) {
    std::string error_msg = err_msg ? err_msg : "Unknown error";
    sqlite3_free(err_msg);
    common::Logger::error("Failed to record migration: %s", error_msg.c_str());
    return common::Error(common::ErrorCode::DATABASE_QUERY_FAILED, error_msg);
  }

  common::Logger::info("Database schema v1 applied successfully");
  return common::Result<void>();
}

common::Result<void> MigrationManager::apply_migration(const Migration& migration) {
  common::Logger::info("Applying migration v%d: %s", migration.version(), migration.name().c_str());

  auto conn_result = ConnectionFactory::acquire_connection();
  if (!conn_result.is_ok()) {
    return conn_result.error();
  }

  auto conn = conn_result.value();
  if (!conn->is_valid()) {
    return common::Error(common::ErrorCode::DATABASE_CONNECTION_FAILED,
                        "Invalid database connection");
  }

  char* err_msg = nullptr;
  int rc = sqlite3_exec(conn->get(), migration.sql().c_str(), nullptr, nullptr, &err_msg);

  if (rc != SQLITE_OK) {
    std::string error_msg = err_msg ? err_msg : "Unknown error";
    sqlite3_free(err_msg);
    common::Logger::error("Migration failed: %s", error_msg.c_str());
    return common::Error(common::ErrorCode::DATABASE_QUERY_FAILED, error_msg);
  }

  common::Logger::info("Migration v%d applied successfully", migration.version());
  return common::Result<void>();
}

common::Result<int> MigrationManager::get_schema_version() {
  auto conn_result = ConnectionFactory::acquire_connection(std::chrono::milliseconds(1000));
  if (!conn_result.is_ok()) {
    return 0;
  }

  auto conn = conn_result.value();
  if (!conn->is_valid()) {
    return 0;
  }

  sqlite3_stmt* stmt = nullptr;
  const char* query = "SELECT MAX(version) FROM schema_versions;";

  int rc = sqlite3_prepare_v2(conn->get(), query, -1, &stmt, nullptr);
  if (rc != SQLITE_OK) {
    sqlite3_finalize(stmt);
    return 0;
  }

  int version = 0;
  if (sqlite3_step(stmt) == SQLITE_ROW) {
    version = sqlite3_column_int(stmt, 0);
  }

  sqlite3_finalize(stmt);
  return version;
}

common::Result<std::vector<Migration>> MigrationManager::get_applied_migrations() {
  std::vector<Migration> migrations;

  auto conn_result = ConnectionFactory::acquire_connection(std::chrono::milliseconds(1000));
  if (!conn_result.is_ok()) {
    return migrations;
  }

  auto conn = conn_result.value();
  if (!conn->is_valid()) {
    return migrations;
  }

  sqlite3_stmt* stmt = nullptr;
  const char* query = "SELECT version, name FROM schema_versions ORDER BY version;";

  int rc = sqlite3_prepare_v2(conn->get(), query, -1, &stmt, nullptr);
  if (rc != SQLITE_OK) {
    sqlite3_finalize(stmt);
    return migrations;
  }

  while (sqlite3_step(stmt) == SQLITE_ROW) {
    int version = sqlite3_column_int(stmt, 0);
    const char* name = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 1));
    migrations.emplace_back(version, name ? name : "", "");
  }

  sqlite3_finalize(stmt);
  return migrations;
}

} // namespace database
