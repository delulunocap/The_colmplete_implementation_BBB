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
      const common::UUID& sensor_id, size_t limit = 100) override;

  common::Result<std::vector<std::shared_ptr<models::SensorReading>>> read_latest(
      size_t limit = 50) override;

  common::Result<void> delete_older_than_days(int days) override;

private:
  static std::shared_ptr<models::SensorReading> row_to_reading(sqlite3_stmt* stmt);
};

} // namespace repositories
