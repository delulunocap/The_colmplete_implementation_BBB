#pragma once

#include "i_reading_repository.hpp"
#include "../database/connection_factory.hpp"

namespace repositories {

class ReadingRepository : public IReadingRepository {
public:
  ReadingRepository() = default;
  ~ReadingRepository() = default;

  common::Result<std::shared_ptr<models::SensorReading>> create(
      const std::shared_ptr<models::SensorReading>& reading) override;

  common::Result<std::vector<std::shared_ptr<models::SensorReading>>> read_by_sensor(
      const common::UUID& sensor_id, int limit = 100, int offset = 0) override;

  common::Result<std::vector<std::shared_ptr<models::SensorReading>>> read_by_time_range(
      const common::UUID& sensor_id,
      const std::chrono::system_clock::time_point& from,
      const std::chrono::system_clock::time_point& to,
      int limit = 100,
      int offset = 0) override;

  common::Result<std::shared_ptr<models::SensorReading>> read_latest(
      const common::UUID& sensor_id) override;

  common::Result<void> delete_older_than(
      const std::chrono::system_clock::time_point& before) override;

private:
  static std::shared_ptr<models::SensorReading> row_to_reading(sqlite3_stmt* stmt);
};

} // namespace repositories
