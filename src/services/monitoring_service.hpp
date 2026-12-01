#pragma once

#include "../common/result.hpp"
#include "../common/uuid.hpp"
#include "../models/sensor.hpp"
#include "../models/sensor_reading.hpp"
#include "../repositories/i_sensor_repository.hpp"
#include "../repositories/i_reading_repository.hpp"
#include "../business/sensor_manager.hpp"
#include <memory>
#include <vector>

namespace services {

class MonitoringService {
public:
  MonitoringService(
    std::shared_ptr<repositories::ISensorRepository> sensor_repo,
    std::shared_ptr<repositories::IReadingRepository> reading_repo,
    std::shared_ptr<business::SensorManager> sensor_manager);

  common::Result<std::vector<std::shared_ptr<models::Sensor>>> get_all_sensors() const;

  common::Result<std::shared_ptr<models::Sensor>> get_sensor(
    const common::UUID& sensor_id) const;

  common::Result<std::vector<std::shared_ptr<models::SensorReading>>> get_sensor_readings(
    const common::UUID& sensor_id,
    int limit = 100,
    int offset = 0) const;

  common::Result<std::vector<std::shared_ptr<models::SensorReading>>> get_readings_by_time_range(
    const common::UUID& sensor_id,
    const std::chrono::system_clock::time_point& from,
    const std::chrono::system_clock::time_point& to,
    int limit = 100) const;

  common::Result<std::shared_ptr<models::SensorReading>> get_latest_reading(
    const common::UUID& sensor_id) const;

  common::Result<models::SensorStatus> get_sensor_status(
    const common::UUID& sensor_id) const;

  common::Result<void> enable_sensor(const common::UUID& sensor_id);
  common::Result<void> disable_sensor(const common::UUID& sensor_id);

private:
  std::shared_ptr<repositories::ISensorRepository> sensor_repo_;
  std::shared_ptr<repositories::IReadingRepository> reading_repo_;
  std::shared_ptr<business::SensorManager> sensor_manager_;
};

} // namespace services
