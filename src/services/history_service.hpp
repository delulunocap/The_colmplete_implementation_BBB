#pragma once

#include "../common/result.hpp"
#include "../common/uuid.hpp"
#include "../models/sensor_reading.hpp"
#include "../models/alarm.hpp"
#include "../repositories/i_reading_repository.hpp"
#include "../repositories/i_alarm_repository.hpp"
#include <memory>
#include <vector>
#include <chrono>

namespace services {

class HistoryService {
public:
  HistoryService(
    std::shared_ptr<repositories::IReadingRepository> reading_repo,
    std::shared_ptr<repositories::IAlarmRepository> alarm_repo);

  // Query sensor readings by time range
  common::Result<std::vector<std::shared_ptr<models::SensorReading>>>
    get_readings(
      const common::UUID& sensor_id,
      const std::chrono::system_clock::time_point& from,
      const std::chrono::system_clock::time_point& to,
      int limit = 1000) const;

  // Convenience methods for common time windows
  common::Result<std::vector<std::shared_ptr<models::SensorReading>>>
    get_readings_last_hour(const common::UUID& sensor_id) const;

  common::Result<std::vector<std::shared_ptr<models::SensorReading>>>
    get_readings_last_6_hours(const common::UUID& sensor_id) const;

  common::Result<std::vector<std::shared_ptr<models::SensorReading>>>
    get_readings_last_24_hours(const common::UUID& sensor_id) const;

  common::Result<std::vector<std::shared_ptr<models::SensorReading>>>
    get_readings_last_7_days(const common::UUID& sensor_id) const;

  common::Result<std::vector<std::shared_ptr<models::SensorReading>>>
    get_readings_last_30_days(const common::UUID& sensor_id) const;

  // Get alarm history
  common::Result<std::vector<std::shared_ptr<models::Alarm>>>
    get_alarm_history(
      const std::chrono::system_clock::time_point& from,
      const std::chrono::system_clock::time_point& to,
      int limit = 500) const;

  common::Result<std::vector<std::shared_ptr<models::Alarm>>>
    get_alarm_history_last_7_days() const;

  // Statistics
  struct ReadingStats {
    float min_value = 0.0f;
    float max_value = 0.0f;
    float avg_value = 0.0f;
    int count = 0;
  };

  common::Result<ReadingStats> get_reading_statistics(
    const common::UUID& sensor_id,
    const std::chrono::system_clock::time_point& from,
    const std::chrono::system_clock::time_point& to) const;

private:
  std::shared_ptr<repositories::IReadingRepository> reading_repo_;
  std::shared_ptr<repositories::IAlarmRepository> alarm_repo_;
};

} // namespace services
