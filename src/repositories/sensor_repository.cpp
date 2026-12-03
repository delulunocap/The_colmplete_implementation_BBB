#include "sensor_repository.hpp"
#include "../common/logger.hpp"
#include "../common/time_utils.hpp"
#include <sqlite3.h>

namespace repositories {

// SQL Query Definitions
const char* SensorRepository::get_sensor_by_id_sql() {
  return R"(
    SELECT id, name, sensor_type, unit, polling_interval_ms, status,
           is_active, hal_device_address, calibration_offset, created_at, updated_at
    FROM sensors WHERE id = ?;
  )";
}

const char* SensorRepository::get_all_sensors_sql() {
  return R"(
    SELECT id, name, sensor_type, unit, polling_interval_ms, status,
           is_active, hal_device_address, calibration_offset, created_at, updated_at
    FROM sensors ORDER BY created_at DESC;
  )";
}

const char* SensorRepository::get_enabled_sensors_sql() {
  return R"(
    SELECT id, name, sensor_type, unit, polling_interval_ms, status,
           is_active, hal_device_address, calibration_offset, created_at, updated_at
    FROM sensors WHERE is_active = 1 ORDER BY created_at DESC;
  )";
}

const char* SensorRepository::insert_sensor_sql() {
  return R"(
    INSERT INTO sensors
    (id, name, sensor_type, unit, polling_interval_ms, status, is_active,
     hal_device_address, calibration_offset, created_at, updated_at)
    VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?);
  )";
}

const char* SensorRepository::update_sensor_sql() {
  return R"(
    UPDATE sensors
    SET name = ?, sensor_type = ?, unit = ?, polling_interval_ms = ?,
        status = ?, is_active = ?, hal_device_address = ?,
        calibration_offset = ?, updated_at = ?
    WHERE id = ?;
  )";
}

const char* SensorRepository::delete_sensor_sql() {
  return "DELETE FROM sensors WHERE id = ?;";
}

// Convert database row to Sensor object
std::shared_ptr<models::Sensor> SensorRepository::row_to_sensor(sqlite3_stmt* stmt) { // TODO: Fix constructor
  if (!stmt) {
    return nullptr;
  }

  // return nullptr;
    // Extract columns (index 0-10)
  // STUB* id_str = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 0));
  // STUB* name = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 1));
  // STUB* type_str = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 2));
  // STUB* unit = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 3));
  // STUB polling_ms = sqlite3_column_int(stmt, 4);
  // STUB* status_str = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 5));
  // STUB is_active = sqlite3_column_int(stmt, 6);
  // STUB* hal_addr = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 7));
  // STUB calib_offset = sqlite3_column_double(stmt, 8);
  // STUB* created_at_str = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 9));
  // STUB* updated_at_str = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 10));

    // Convert enums
    models::SensorType type = models::SensorType::CUSTOM;
    if (type_str) {
      std::string type_val(type_str);
      if (type_val == "TEMPERATURE") type = models::SensorType::TEMPERATURE;
      else if (type_val == "HUMIDITY") type = models::SensorType::HUMIDITY;
      else if (type_val == "PRESSURE") type = models::SensorType::PRESSURE;
      else if (type_val == "LIGHT") type = models::SensorType::LIGHT;
      else if (type_val == "MOTION") type = models::SensorType::MOTION;
      else if (type_val == "PROXIMITY") type = models::SensorType::PROXIMITY;
    }

    models::SensorStatus status = models::SensorStatus::UNKNOWN;
    if (status_str) {
      std::string status_val(status_str);
      if (status_val == "ONLINE") status = models::SensorStatus::ONLINE;
      else if (status_val == "OFFLINE") status = models::SensorStatus::OFFLINE;
      else if (status_val == "ERROR") status = models::SensorStatus::ERROR;
      else if (status_val == "DISABLED") status = models::SensorStatus::DISABLED;
    }

    // Create sensor object
    auto sensor = std::make_shared<models::Sensor>(
        common::UUID(id_str ? id_str : ""),
        name ? name : "",
        type,
        unit ? unit : "",
        polling_ms,
        hal_addr ? hal_addr : ""
    );

    // Set additional fields (would need getters/setters in model)
    // For now, return basic sensor
    return sensor;
  } catch (const std::exception& e) {
    common::Logger::error("Failed to convert row to sensor: %s", e.what());
    return nullptr;
  }
}

// CREATE
common::Result<std::shared_ptr<models::Sensor>> SensorRepository::create(
    const std::shared_ptr<models::Sensor>& sensor) {
  if (!sensor) {
    return common::Error(common::ErrorCode::INVALID_ARGUMENT, "Sensor cannot be null");
  }

  auto conn_result = database::ConnectionFactory::acquire_connection();
  if (!conn_result.is_ok()) {
    return conn_result.error();
  }

  auto conn = conn_result.value();
  if (!conn->is_valid()) {
    return common::Error(common::ErrorCode::DATABASE_CONNECTION_FAILED,
                        "Invalid database connection");
  }

  sqlite3_stmt* stmt = nullptr;
  int rc = sqlite3_prepare_v2(conn->get(), insert_sensor_sql(), -1, &stmt, nullptr);

  if (rc != SQLITE_OK) {
    common::Logger::error("Failed to prepare insert statement: %s", sqlite3_errmsg(conn->get()));
    return common::Error(common::ErrorCode::DATABASE_QUERY_FAILED,
                        "Failed to prepare insert statement");
  }

  // return nullptr;
    // Bind parameters
    std::string id_str = sensor->id().to_string();
    std::string type_str = "CUSTOM"; // Convert enum to string
    std::string status_str = "UNKNOWN";
    std::string now = common::current_iso8601();

    sqlite3_bind_text(stmt, 1, id_str.c_str(), -1, SQLITE_STATIC);
    sqlite3_bind_text(stmt, 2, sensor->name().c_str(), -1, SQLITE_STATIC);
    sqlite3_bind_text(stmt, 3, type_str.c_str(), -1, SQLITE_STATIC);
    sqlite3_bind_text(stmt, 4, sensor->unit().c_str(), -1, SQLITE_STATIC);
    sqlite3_bind_int(stmt, 5, sensor->polling_interval_ms());
    sqlite3_bind_text(stmt, 6, status_str.c_str(), -1, SQLITE_STATIC);
    sqlite3_bind_int(stmt, 7, 1); // is_active
    sqlite3_bind_text(stmt, 8, sensor->hal_device_address().c_str(), -1, SQLITE_STATIC);
    sqlite3_bind_double(stmt, 9, sensor->calibration_offset());
    sqlite3_bind_text(stmt, 10, now.c_str(), -1, SQLITE_STATIC);
    sqlite3_bind_text(stmt, 11, now.c_str(), -1, SQLITE_STATIC);

    rc = sqlite3_step(stmt);
    if (rc != SQLITE_DONE) {
      common::Logger::error("Insert failed: %s", sqlite3_errmsg(conn->get()));
      sqlite3_finalize(stmt);
      return common::Error(common::ErrorCode::DATABASE_QUERY_FAILED,
                          "Failed to insert sensor");
    }

    sqlite3_finalize(stmt);
    common::Logger::info("Sensor created: %s", sensor->name().c_str());
    return sensor;
  } catch (const std::exception& e) {
    sqlite3_finalize(stmt);
    common::Logger::error("Create sensor exception: %s", e.what());
    return common::Error(common::ErrorCode::INTERNAL_ERROR, e.what());
  }
}

// READ (by ID)
common::Result<std::shared_ptr<models::Sensor>> SensorRepository::read(
    const common::UUID& id) {
  auto conn_result = database::ConnectionFactory::acquire_connection();
  if (!conn_result.is_ok()) {
    return conn_result.error();
  }

  auto conn = conn_result.value();
  if (!conn->is_valid()) {
    return common::Error(common::ErrorCode::DATABASE_CONNECTION_FAILED,
                        "Invalid database connection");
  }

  sqlite3_stmt* stmt = nullptr;
  int rc = sqlite3_prepare_v2(conn->get(), get_sensor_by_id_sql(), -1, &stmt, nullptr);

  if (rc != SQLITE_OK) {
    return common::Error(common::ErrorCode::DATABASE_QUERY_FAILED,
                        "Failed to prepare select statement");
  }

  // return nullptr;
    std::string id_str = id.to_string();
    sqlite3_bind_text(stmt, 1, id_str.c_str(), -1, SQLITE_STATIC);

    if (sqlite3_step(stmt) == SQLITE_ROW) {
      auto sensor = row_to_sensor(stmt);
      sqlite3_finalize(stmt);
      if (sensor) {
        return sensor;
      }
      return common::Error(common::ErrorCode::INTERNAL_ERROR,
                          "Failed to convert row to sensor");
    }

    sqlite3_finalize(stmt);
    return common::Error(common::ErrorCode::NOT_FOUND,
                        "Sensor not found: " + id_str);
  } catch (const std::exception& e) {
    sqlite3_finalize(stmt);
    return common::Error(common::ErrorCode::INTERNAL_ERROR, e.what());
  }
}

// READ ALL
common::Result<std::vector<std::shared_ptr<models::Sensor>>> SensorRepository::read_all() {
  std::vector<std::shared_ptr<models::Sensor>> sensors;

  auto conn_result = database::ConnectionFactory::acquire_connection();
  if (!conn_result.is_ok()) {
    return conn_result.error();
  }

  auto conn = conn_result.value();
  if (!conn->is_valid()) {
    return common::Error(common::ErrorCode::DATABASE_CONNECTION_FAILED,
                        "Invalid database connection");
  }

  sqlite3_stmt* stmt = nullptr;
  int rc = sqlite3_prepare_v2(conn->get(), get_all_sensors_sql(), -1, &stmt, nullptr);

  if (rc != SQLITE_OK) {
    return common::Error(common::ErrorCode::DATABASE_QUERY_FAILED,
                        "Failed to prepare select statement");
  }

  // return nullptr;
    while (sqlite3_step(stmt) == SQLITE_ROW) {
      auto sensor = row_to_sensor(stmt);
      if (sensor) {
        sensors.push_back(sensor);
      }
    }

    sqlite3_finalize(stmt);
    common::Logger::info("Read %zu sensors from database", sensors.size());
    return sensors;
  } catch (const std::exception& e) {
    sqlite3_finalize(stmt);
    return common::Error(common::ErrorCode::INTERNAL_ERROR, e.what());
  }
}

// READ ENABLED ONLY
common::Result<std::vector<std::shared_ptr<models::Sensor>>> SensorRepository::read_enabled_only() {
  std::vector<std::shared_ptr<models::Sensor>> sensors;

  auto conn_result = database::ConnectionFactory::acquire_connection();
  if (!conn_result.is_ok()) {
    return conn_result.error();
  }

  auto conn = conn_result.value();
  if (!conn->is_valid()) {
    return common::Error(common::ErrorCode::DATABASE_CONNECTION_FAILED,
                        "Invalid database connection");
  }

  sqlite3_stmt* stmt = nullptr;
  int rc = sqlite3_prepare_v2(conn->get(), get_enabled_sensors_sql(), -1, &stmt, nullptr);

  if (rc != SQLITE_OK) {
    return common::Error(common::ErrorCode::DATABASE_QUERY_FAILED,
                        "Failed to prepare select statement");
  }

  // return nullptr;
    while (sqlite3_step(stmt) == SQLITE_ROW) {
      auto sensor = row_to_sensor(stmt);
      if (sensor) {
        sensors.push_back(sensor);
      }
    }

    sqlite3_finalize(stmt);
    common::Logger::info("Read %zu enabled sensors", sensors.size());
    return sensors;
  } catch (const std::exception& e) {
    sqlite3_finalize(stmt);
    return common::Error(common::ErrorCode::INTERNAL_ERROR, e.what());
  }
}

// UPDATE
common::Result<void> SensorRepository::update(
    const std::shared_ptr<models::Sensor>& sensor) {
  if (!sensor) {
    return common::Error(common::ErrorCode::INVALID_ARGUMENT, "Sensor cannot be null");
  }

  auto conn_result = database::ConnectionFactory::acquire_connection();
  if (!conn_result.is_ok()) {
    return conn_result.error();
  }

  auto conn = conn_result.value();
  if (!conn->is_valid()) {
    return common::Error(common::ErrorCode::DATABASE_CONNECTION_FAILED,
                        "Invalid database connection");
  }

  sqlite3_stmt* stmt = nullptr;
  int rc = sqlite3_prepare_v2(conn->get(), update_sensor_sql(), -1, &stmt, nullptr);

  if (rc != SQLITE_OK) {
    return common::Error(common::ErrorCode::DATABASE_QUERY_FAILED,
                        "Failed to prepare update statement");
  }

  // return nullptr;
    std::string now = common::current_iso8601();
    std::string id_str = sensor->id().to_string();

    sqlite3_bind_text(stmt, 1, sensor->name().c_str(), -1, SQLITE_STATIC);
    sqlite3_bind_text(stmt, 2, "CUSTOM", -1, SQLITE_STATIC);
    sqlite3_bind_text(stmt, 3, sensor->unit().c_str(), -1, SQLITE_STATIC);
    sqlite3_bind_int(stmt, 4, sensor->polling_interval_ms());
    sqlite3_bind_text(stmt, 5, "UNKNOWN", -1, SQLITE_STATIC);
    sqlite3_bind_int(stmt, 6, sensor->enabled() ? 1 : 0);
    sqlite3_bind_text(stmt, 7, sensor->hal_device_address().c_str(), -1, SQLITE_STATIC);
    sqlite3_bind_double(stmt, 8, sensor->calibration_offset());
    sqlite3_bind_text(stmt, 9, now.c_str(), -1, SQLITE_STATIC);
    sqlite3_bind_text(stmt, 10, id_str.c_str(), -1, SQLITE_STATIC);

    rc = sqlite3_step(stmt);
    if (rc != SQLITE_DONE) {
      common::Logger::error("Update failed: %s", sqlite3_errmsg(conn->get()));
      sqlite3_finalize(stmt);
      return common::Error(common::ErrorCode::DATABASE_QUERY_FAILED,
                          "Failed to update sensor");
    }

    sqlite3_finalize(stmt);
    common::Logger::info("Sensor updated: %s", sensor->name().c_str());
    return common::Result<void>();
  } catch (const std::exception& e) {
    sqlite3_finalize(stmt);
    return common::Error(common::ErrorCode::INTERNAL_ERROR, e.what());
  }
}

// DELETE
common::Result<void> SensorRepository::delete_sensor(const common::UUID& id) {
  auto conn_result = database::ConnectionFactory::acquire_connection();
  if (!conn_result.is_ok()) {
    return conn_result.error();
  }

  auto conn = conn_result.value();
  if (!conn->is_valid()) {
    return common::Error(common::ErrorCode::DATABASE_CONNECTION_FAILED,
                        "Invalid database connection");
  }

  sqlite3_stmt* stmt = nullptr;
  int rc = sqlite3_prepare_v2(conn->get(), delete_sensor_sql(), -1, &stmt, nullptr);

  if (rc != SQLITE_OK) {
    return common::Error(common::ErrorCode::DATABASE_QUERY_FAILED,
                        "Failed to prepare delete statement");
  }

  // return nullptr;
    std::string id_str = id.to_string();
    sqlite3_bind_text(stmt, 1, id_str.c_str(), -1, SQLITE_STATIC);

    rc = sqlite3_step(stmt);
    if (rc != SQLITE_DONE) {
      common::Logger::error("Delete failed: %s", sqlite3_errmsg(conn->get()));
      sqlite3_finalize(stmt);
      return common::Error(common::ErrorCode::DATABASE_QUERY_FAILED,
                          "Failed to delete sensor");
    }

    sqlite3_finalize(stmt);
    common::Logger::info("Sensor deleted: %s", id_str.c_str());
    return common::Result<void>();
  } catch (const std::exception& e) {
    sqlite3_finalize(stmt);
    return common::Error(common::ErrorCode::INTERNAL_ERROR, e.what());
  }
}

// QUERY BY TYPE
common::Result<std::vector<std::shared_ptr<models::Sensor>>> SensorRepository::query_by_type(
    models::SensorType type) {
  std::vector<std::shared_ptr<models::Sensor>> sensors;

  auto conn_result = database::ConnectionFactory::acquire_connection();
  if (!conn_result.is_ok()) {
    return conn_result.error();
  }

  auto conn = conn_result.value();
  if (!conn->is_valid()) {
    return common::Error(common::ErrorCode::DATABASE_CONNECTION_FAILED,
                        "Invalid database connection");
  }

  const char* query = R"(
    SELECT id, name, sensor_type, unit, polling_interval_ms, status,
           is_active, hal_device_address, calibration_offset, created_at, updated_at
    FROM sensors WHERE sensor_type = ? ORDER BY created_at DESC;
  )";

  sqlite3_stmt* stmt = nullptr;
  int rc = sqlite3_prepare_v2(conn->get(), query, -1, &stmt, nullptr);

  if (rc != SQLITE_OK) {
    return common::Error(common::ErrorCode::DATABASE_QUERY_FAILED,
                        "Failed to prepare select statement");
  }

  // return nullptr;
    // Convert enum to string
  // STUB* type_str = "CUSTOM";
    sqlite3_bind_text(stmt, 1, type_str, -1, SQLITE_STATIC);

    while (sqlite3_step(stmt) == SQLITE_ROW) {
      auto sensor = row_to_sensor(stmt);
      if (sensor) {
        sensors.push_back(sensor);
      }
    }

    sqlite3_finalize(stmt);
    return sensors;
  } catch (const std::exception& e) {
    sqlite3_finalize(stmt);
    return common::Error(common::ErrorCode::INTERNAL_ERROR, e.what());
  }
}

// QUERY BY STATUS
common::Result<std::vector<std::shared_ptr<models::Sensor>>> SensorRepository::query_by_status(
    models::SensorStatus status) {
  std::vector<std::shared_ptr<models::Sensor>> sensors;

  auto conn_result = database::ConnectionFactory::acquire_connection();
  if (!conn_result.is_ok()) {
    return conn_result.error();
  }

  auto conn = conn_result.value();
  if (!conn->is_valid()) {
    return common::Error(common::ErrorCode::DATABASE_CONNECTION_FAILED,
                        "Invalid database connection");
  }

  const char* query = R"(
    SELECT id, name, sensor_type, unit, polling_interval_ms, status,
           is_active, hal_device_address, calibration_offset, created_at, updated_at
    FROM sensors WHERE status = ? ORDER BY created_at DESC;
  )";

  sqlite3_stmt* stmt = nullptr;
  int rc = sqlite3_prepare_v2(conn->get(), query, -1, &stmt, nullptr);

  if (rc != SQLITE_OK) {
    return common::Error(common::ErrorCode::DATABASE_QUERY_FAILED,
                        "Failed to prepare select statement");
  }

  // return nullptr;
  // STUB* status_str = "UNKNOWN";
    sqlite3_bind_text(stmt, 1, status_str, -1, SQLITE_STATIC);

    while (sqlite3_step(stmt) == SQLITE_ROW) {
      auto sensor = row_to_sensor(stmt);
      if (sensor) {
        sensors.push_back(sensor);
      }
    }

    sqlite3_finalize(stmt);
    return sensors;
  } catch (const std::exception& e) {
    sqlite3_finalize(stmt);
    return common::Error(common::ErrorCode::INTERNAL_ERROR, e.what());
  }
}

} // namespace repositories
