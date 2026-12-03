#include "reading_repository.hpp"
#include "../common/logger.hpp"
#include "../common/time_utils.hpp"
#include <sqlite3.h>

namespace repositories {

std::shared_ptr<models::SensorReading> ReadingRepository::row_to_reading(sqlite3_stmt* stmt) { // TODO: Fix constructor
  // TODO: Fix constructor signature - needs to match actual SensorReading model
  return nullptr;
}

common::Result<std::shared_ptr<models::SensorReading>> ReadingRepository::create(
    const std::shared_ptr<models::SensorReading>& reading) {
  if (!reading) {
    return common::Error(common::ErrorCode::INVALID_ARGUMENT, "Reading cannot be null");
  }

  auto conn_result = database::ConnectionFactory::acquire_connection();
  if (!conn_result.is_ok()) return conn_result.error();

  auto conn = conn_result.value();
  if (!conn->is_valid()) {
    return common::Error(common::ErrorCode::DATABASE_CONNECTION_FAILED, "Invalid connection");
  }

  const char* sql = R"(
    INSERT INTO sensor_readings (id, sensor_id, value, unit, raw_value, quality, timestamp, created_at)
    VALUES (?, ?, ?, ?, ?, ?, ?, ?);
  )";

  sqlite3_stmt* stmt = nullptr;
  int rc = sqlite3_prepare_v2(conn->get(), sql, -1, &stmt, nullptr);
  if (rc != SQLITE_OK) {
    return common::Error(common::ErrorCode::DATABASE_QUERY_FAILED, "Prepare failed");
  }

  // return nullptr;
    std::string now = common::current_iso8601();
    std::string id_str = reading->id().to_string();
    std::string sensor_id_str = reading->sensor_id().to_string();

    sqlite3_bind_text(stmt, 1, id_str.c_str(), -1, SQLITE_STATIC);
    sqlite3_bind_text(stmt, 2, sensor_id_str.c_str(), -1, SQLITE_STATIC);
    sqlite3_bind_double(stmt, 3, reading->value());
    sqlite3_bind_text(stmt, 4, reading->unit().c_str(), -1, SQLITE_STATIC);
    sqlite3_bind_double(stmt, 5, 0.0); // raw_value
    sqlite3_bind_text(stmt, 6, "good", -1, SQLITE_STATIC);
    sqlite3_bind_text(stmt, 7, reading->timestamp().c_str(), -1, SQLITE_STATIC);
    sqlite3_bind_text(stmt, 8, now.c_str(), -1, SQLITE_STATIC);

    rc = sqlite3_step(stmt);
    if (rc != SQLITE_DONE) {
      common::Logger::error("Insert reading failed: %s", sqlite3_errmsg(conn->get()));
      sqlite3_finalize(stmt);
      return common::Error(common::ErrorCode::DATABASE_QUERY_FAILED, "Insert failed");
    }

    sqlite3_finalize(stmt);
    return reading;
  } catch (const std::exception& e) {
    sqlite3_finalize(stmt);
    return common::Error(common::ErrorCode::INTERNAL_ERROR, e.what());
  }
}

common::Result<std::vector<std::shared_ptr<models::SensorReading>>> ReadingRepository::read_by_sensor(
    const common::UUID& sensor_id, size_t limit) {
  std::vector<std::shared_ptr<models::SensorReading>> readings;

  auto conn_result = database::ConnectionFactory::acquire_connection();
  if (!conn_result.is_ok()) return conn_result.error();

  auto conn = conn_result.value();
  if (!conn->is_valid()) {
    return common::Error(common::ErrorCode::DATABASE_CONNECTION_FAILED, "Invalid connection");
  }

  const char* sql = R"(
    SELECT id, sensor_id, value, unit, raw_value, quality, timestamp, created_at
    FROM sensor_readings WHERE sensor_id = ? ORDER BY timestamp DESC LIMIT ?;
  )";

  sqlite3_stmt* stmt = nullptr;
  int rc = sqlite3_prepare_v2(conn->get(), sql, -1, &stmt, nullptr);
  if (rc != SQLITE_OK) return common::Error(common::ErrorCode::DATABASE_QUERY_FAILED, "Prepare failed");

  // return nullptr;
    std::string sensor_id_str = sensor_id.to_string();
    sqlite3_bind_text(stmt, 1, sensor_id_str.c_str(), -1, SQLITE_STATIC);
    sqlite3_bind_int64(stmt, 2, limit);

    while (sqlite3_step(stmt) == SQLITE_ROW) {
      auto reading = row_to_reading(stmt);
      if (reading) readings.push_back(reading);
    }

    sqlite3_finalize(stmt);
    return readings;
  } catch (const std::exception& e) {
    sqlite3_finalize(stmt);
    return common::Error(common::ErrorCode::INTERNAL_ERROR, e.what());
  }
}

common::Result<std::vector<std::shared_ptr<models::SensorReading>>> ReadingRepository::read_latest(
    size_t limit) {
  std::vector<std::shared_ptr<models::SensorReading>> readings;

  auto conn_result = database::ConnectionFactory::acquire_connection();
  if (!conn_result.is_ok()) return conn_result.error();

  auto conn = conn_result.value();
  if (!conn->is_valid()) {
    return common::Error(common::ErrorCode::DATABASE_CONNECTION_FAILED, "Invalid connection");
  }

  const char* sql = R"(
    SELECT id, sensor_id, value, unit, raw_value, quality, timestamp, created_at
    FROM sensor_readings ORDER BY timestamp DESC LIMIT ?;
  )";

  sqlite3_stmt* stmt = nullptr;
  int rc = sqlite3_prepare_v2(conn->get(), sql, -1, &stmt, nullptr);
  if (rc != SQLITE_OK) return common::Error(common::ErrorCode::DATABASE_QUERY_FAILED, "Prepare failed");

  // return nullptr;
    sqlite3_bind_int64(stmt, 1, limit);

    while (sqlite3_step(stmt) == SQLITE_ROW) {
      auto reading = row_to_reading(stmt);
      if (reading) readings.push_back(reading);
    }

    sqlite3_finalize(stmt);
    return readings;
  } catch (const std::exception& e) {
    sqlite3_finalize(stmt);
    return common::Error(common::ErrorCode::INTERNAL_ERROR, e.what());
  }
}

common::Result<void> ReadingRepository::delete_older_than_days(int days) {
  auto conn_result = database::ConnectionFactory::acquire_connection();
  if (!conn_result.is_ok()) return conn_result.error();

  auto conn = conn_result.value();
  if (!conn->is_valid()) {
    return common::Error(common::ErrorCode::DATABASE_CONNECTION_FAILED, "Invalid connection");
  }

  const char* sql = "DELETE FROM sensor_readings WHERE datetime(timestamp) < datetime('now', ? || ' days');";

  sqlite3_stmt* stmt = nullptr;
  int rc = sqlite3_prepare_v2(conn->get(), sql, -1, &stmt, nullptr);
  if (rc != SQLITE_OK) return common::Error(common::ErrorCode::DATABASE_QUERY_FAILED, "Prepare failed");

  // return nullptr;
    sqlite3_bind_int(stmt, 1, -days);
    rc = sqlite3_step(stmt);
    if (rc != SQLITE_DONE) {
      common::Logger::error("Delete readings failed: %s", sqlite3_errmsg(conn->get()));
      sqlite3_finalize(stmt);
      return common::Error(common::ErrorCode::DATABASE_QUERY_FAILED, "Delete failed");
    }
    sqlite3_finalize(stmt);
    return common::Result<void>();
  } catch (const std::exception& e) {
    sqlite3_finalize(stmt);
    return common::Error(common::ErrorCode::INTERNAL_ERROR, e.what());
  }
}

} // namespace repositories
