#include "reading_repository.hpp"
#include "../common/logger.hpp"
#include "../common/time_utils.hpp"
#include <sqlite3.h>

namespace repositories {

std::shared_ptr<models::SensorReading> ReadingRepository::row_to_reading(sqlite3_stmt* stmt) {
  if (!stmt) return nullptr;
  try {
    const char* id_str = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 0));
    const char* sensor_id_str = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 1));
    double value = sqlite3_column_double(stmt, 2);

    auto reading = std::make_shared<models::SensorReading>(
        common::UUID(id_str ? id_str : ""),
        common::UUID(sensor_id_str ? sensor_id_str : ""),
        common::now(),
        static_cast<float>(value),
        models::ReadingQuality::GOOD,
        0.0f
    );
    return reading;
  } catch (const std::exception& e) {
    common::Logger::error("Failed to convert row to reading: %s", e.what());
    return nullptr;
  }
}

common::Result<std::shared_ptr<models::SensorReading>> ReadingRepository::create(
    const std::shared_ptr<models::SensorReading>& reading) {
  if (!reading) {
    return common::Error(common::ErrorCode::INVALID_ARGUMENT, "Reading cannot be null");
  }

  sqlite3_stmt* stmt = nullptr;
  try {
    auto conn_result = database::ConnectionFactory::acquire_connection();
    if (!conn_result.is_ok()) return conn_result.error();

    auto conn = conn_result.value();
    if (!conn->is_valid()) {
      return common::Error(common::ErrorCode::DATABASE_CONNECTION_FAILED, "Invalid connection");
    }

    const char* sql = "INSERT INTO readings (id, sensor_id, value, timestamp, quality, margin, created_at) VALUES (?, ?, ?, ?, ?, ?, ?);";
    int rc = sqlite3_prepare_v2(conn->get(), sql, -1, &stmt, nullptr);

    if (rc != SQLITE_OK) {
      return common::Error(common::ErrorCode::DATABASE_QUERY_FAILED, "Failed to prepare");
    }

    std::string id_str = reading->id().to_string();
    std::string sensor_id_str = reading->sensor_id().to_string();
    std::string timestamp_str = common::to_iso8601(reading->timestamp());
    std::string now = common::current_iso8601();

    sqlite3_bind_text(stmt, 1, id_str.c_str(), -1, SQLITE_STATIC);
    sqlite3_bind_text(stmt, 2, sensor_id_str.c_str(), -1, SQLITE_STATIC);
    sqlite3_bind_double(stmt, 3, reading->value());
    sqlite3_bind_text(stmt, 4, timestamp_str.c_str(), -1, SQLITE_STATIC);
    sqlite3_bind_text(stmt, 5, "GOOD", -1, SQLITE_STATIC);
    sqlite3_bind_double(stmt, 6, 0.0);
    sqlite3_bind_text(stmt, 7, now.c_str(), -1, SQLITE_STATIC);

    rc = sqlite3_step(stmt);
    sqlite3_finalize(stmt);

    if (rc != SQLITE_DONE) {
      return common::Error(common::ErrorCode::DATABASE_QUERY_FAILED, "Failed to create reading");
    }

    return reading;
  } catch (const std::exception& e) {
    if (stmt) sqlite3_finalize(stmt);
    common::Logger::error("Create reading failed: %s", e.what());
    return common::Error(common::ErrorCode::INTERNAL_ERROR, e.what());
  }
}

common::Result<std::vector<std::shared_ptr<models::SensorReading>>> ReadingRepository::read_by_sensor(
    const common::UUID& sensor_id, int limit, int offset) {
  std::vector<std::shared_ptr<models::SensorReading>> readings;
  try {
    auto conn_result = database::ConnectionFactory::acquire_connection();
    if (!conn_result.is_ok()) return conn_result.error();

    auto conn = conn_result.value();
    if (!conn->is_valid()) {
      return common::Error(common::ErrorCode::DATABASE_CONNECTION_FAILED, "Invalid connection");
    }

    const char* sql = "SELECT id, sensor_id, value, timestamp, quality, margin, created_at FROM readings WHERE sensor_id = ? ORDER BY timestamp DESC LIMIT ? OFFSET ?;";
    sqlite3_stmt* stmt = nullptr;
    int rc = sqlite3_prepare_v2(conn->get(), sql, -1, &stmt, nullptr);

    if (rc != SQLITE_OK) {
      return common::Error(common::ErrorCode::DATABASE_QUERY_FAILED, "Failed to prepare");
    }

    std::string sensor_id_str = sensor_id.to_string();
    sqlite3_bind_text(stmt, 1, sensor_id_str.c_str(), -1, SQLITE_STATIC);
    sqlite3_bind_int(stmt, 2, limit);
    sqlite3_bind_int(stmt, 3, offset);

    while (sqlite3_step(stmt) == SQLITE_ROW) {
      auto reading = row_to_reading(stmt);
      if (reading) readings.push_back(reading);
    }

    sqlite3_finalize(stmt);
    return readings;
  } catch (const std::exception& e) {
    common::Logger::error("Read readings by sensor failed: %s", e.what());
    return common::Error(common::ErrorCode::INTERNAL_ERROR, e.what());
  }
}

common::Result<std::vector<std::shared_ptr<models::SensorReading>>> ReadingRepository::read_by_time_range(
    const common::UUID& sensor_id,
    const std::chrono::system_clock::time_point& from,
    const std::chrono::system_clock::time_point& to,
    int limit,
    int offset) {
  std::vector<std::shared_ptr<models::SensorReading>> readings;
  try {
    auto conn_result = database::ConnectionFactory::acquire_connection();
    if (!conn_result.is_ok()) return conn_result.error();

    auto conn = conn_result.value();
    if (!conn->is_valid()) {
      return common::Error(common::ErrorCode::DATABASE_CONNECTION_FAILED, "Invalid connection");
    }

    const char* sql = "SELECT id, sensor_id, value, timestamp, quality, margin, created_at FROM readings WHERE sensor_id = ? AND timestamp >= ? AND timestamp <= ? ORDER BY timestamp DESC LIMIT ? OFFSET ?;";
    sqlite3_stmt* stmt = nullptr;
    int rc = sqlite3_prepare_v2(conn->get(), sql, -1, &stmt, nullptr);

    if (rc != SQLITE_OK) {
      return common::Error(common::ErrorCode::DATABASE_QUERY_FAILED, "Failed to prepare");
    }

    std::string sensor_id_str = sensor_id.to_string();
    std::string from_str = common::to_iso8601(from);
    std::string to_str = common::to_iso8601(to);

    sqlite3_bind_text(stmt, 1, sensor_id_str.c_str(), -1, SQLITE_STATIC);
    sqlite3_bind_text(stmt, 2, from_str.c_str(), -1, SQLITE_STATIC);
    sqlite3_bind_text(stmt, 3, to_str.c_str(), -1, SQLITE_STATIC);
    sqlite3_bind_int(stmt, 4, limit);
    sqlite3_bind_int(stmt, 5, offset);

    while (sqlite3_step(stmt) == SQLITE_ROW) {
      auto reading = row_to_reading(stmt);
      if (reading) readings.push_back(reading);
    }

    sqlite3_finalize(stmt);
    return readings;
  } catch (const std::exception& e) {
    common::Logger::error("Read readings by time range failed: %s", e.what());
    return common::Error(common::ErrorCode::INTERNAL_ERROR, e.what());
  }
}

common::Result<std::shared_ptr<models::SensorReading>> ReadingRepository::read_latest(
    const common::UUID& sensor_id) {
  try {
    auto conn_result = database::ConnectionFactory::acquire_connection();
    if (!conn_result.is_ok()) return conn_result.error();

    auto conn = conn_result.value();
    if (!conn->is_valid()) {
      return common::Error(common::ErrorCode::DATABASE_CONNECTION_FAILED, "Invalid connection");
    }

    const char* sql = "SELECT id, sensor_id, value, timestamp, quality, margin, created_at FROM readings WHERE sensor_id = ? ORDER BY timestamp DESC LIMIT 1;";
    sqlite3_stmt* stmt = nullptr;
    int rc = sqlite3_prepare_v2(conn->get(), sql, -1, &stmt, nullptr);

    if (rc != SQLITE_OK) {
      return common::Error(common::ErrorCode::DATABASE_QUERY_FAILED, "Failed to prepare");
    }

    std::string sensor_id_str = sensor_id.to_string();
    sqlite3_bind_text(stmt, 1, sensor_id_str.c_str(), -1, SQLITE_STATIC);

    if (sqlite3_step(stmt) == SQLITE_ROW) {
      auto reading = row_to_reading(stmt);
      sqlite3_finalize(stmt);
      if (reading) return reading;
      return common::Error(common::ErrorCode::NOT_FOUND, "No readings found");
    }

    sqlite3_finalize(stmt);
    return common::Error(common::ErrorCode::NOT_FOUND, "No readings found");
  } catch (const std::exception& e) {
    common::Logger::error("Read latest reading failed: %s", e.what());
    return common::Error(common::ErrorCode::INTERNAL_ERROR, e.what());
  }
}

common::Result<void> ReadingRepository::delete_older_than(
    const std::chrono::system_clock::time_point& before) {
  sqlite3_stmt* stmt = nullptr;
  try {
    auto conn_result = database::ConnectionFactory::acquire_connection();
    if (!conn_result.is_ok()) return conn_result.error();

    auto conn = conn_result.value();
    if (!conn->is_valid()) {
      return common::Error(common::ErrorCode::DATABASE_CONNECTION_FAILED, "Invalid connection");
    }

    const char* sql = "DELETE FROM readings WHERE timestamp < ?;";
    int rc = sqlite3_prepare_v2(conn->get(), sql, -1, &stmt, nullptr);

    if (rc != SQLITE_OK) {
      return common::Error(common::ErrorCode::DATABASE_QUERY_FAILED, "Failed to prepare");
    }

    std::string before_str = common::to_iso8601(before);
    sqlite3_bind_text(stmt, 1, before_str.c_str(), -1, SQLITE_STATIC);

    rc = sqlite3_step(stmt);
    sqlite3_finalize(stmt);

    if (rc != SQLITE_DONE) {
      return common::Error(common::ErrorCode::DATABASE_QUERY_FAILED, "Failed to delete old readings");
    }

    common::Logger::info("Old readings deleted (before %s)", before_str.c_str());
    return common::Result<void>();
  } catch (const std::exception& e) {
    if (stmt) sqlite3_finalize(stmt);
    common::Logger::error("Delete old readings failed: %s", e.what());
    return common::Error(common::ErrorCode::INTERNAL_ERROR, e.what());
  }
}

} // namespace repositories
