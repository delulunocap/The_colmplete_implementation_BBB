#pragma once

#include "i_sensor_repository.hpp"
#include "../database/connection_factory.hpp"

namespace repositories {

class SensorRepository : public ISensorRepository {
public:
  SensorRepository() = default;
  ~SensorRepository() = default;

  // CRUD operations
  common::Result<std::shared_ptr<models::Sensor>> create(
      const std::shared_ptr<models::Sensor>& sensor) override;

  common::Result<std::shared_ptr<models::Sensor>> read(
      const common::UUID& id) override;

  common::Result<std::vector<std::shared_ptr<models::Sensor>>> read_all() override;

  common::Result<std::vector<std::shared_ptr<models::Sensor>>> read_enabled_only() override;

  common::Result<void> update(
      const std::shared_ptr<models::Sensor>& sensor) override;

  common::Result<void> delete_sensor(const common::UUID& id) override;

  // Query operations
  common::Result<std::vector<std::shared_ptr<models::Sensor>>> query_by_type(
      models::SensorType type) override;

  common::Result<std::vector<std::shared_ptr<models::Sensor>>> query_by_status(
      models::SensorStatus status) override;

private:
  // Helper to convert database row to Sensor object
  static std::shared_ptr<models::Sensor> row_to_sensor(sqlite3_stmt* stmt);

  // SQL query helpers
  static const char* get_sensor_by_id_sql();
  static const char* get_all_sensors_sql();
  static const char* get_enabled_sensors_sql();
  static const char* insert_sensor_sql();
  static const char* update_sensor_sql();
  static const char* delete_sensor_sql();
};

} // namespace repositories
