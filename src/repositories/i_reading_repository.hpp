#pragma once

#include "../common/result.hpp"
#include "../common/uuid.hpp"
#include "../models/sensor_reading.hpp"
#include <vector>
#include <memory>
#include <chrono>

namespace repositories {

class IReadingRepository {
public:
  virtual ~IReadingRepository() = default;

  virtual common::Result<std::shared_ptr<models::SensorReading>> create(
    const std::shared_ptr<models::SensorReading>& reading) = 0;

  virtual common::Result<std::vector<std::shared_ptr<models::SensorReading>>>
    read_by_sensor(const common::UUID& sensor_id, int limit = 100, int offset = 0) = 0;

  virtual common::Result<std::vector<std::shared_ptr<models::SensorReading>>>
    read_by_time_range(
      const common::UUID& sensor_id,
      const std::chrono::system_clock::time_point& from,
      const std::chrono::system_clock::time_point& to,
      int limit = 100,
      int offset = 0) = 0;

  virtual common::Result<std::shared_ptr<models::SensorReading>>
    read_latest(const common::UUID& sensor_id) = 0;

  virtual common::Result<void> delete_older_than(
    const std::chrono::system_clock::time_point& before) = 0;
};

} // namespace repositories
