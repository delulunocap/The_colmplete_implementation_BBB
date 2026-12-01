#include "history_service.hpp"

namespace services {

HistoryService::HistoryService(
    std::shared_ptr<repositories::IReadingRepository> reading_repo,
    std::shared_ptr<repositories::IAlarmRepository> alarm_repo)
    : reading_repo_(reading_repo), alarm_repo_(alarm_repo) {}

common::Result<std::vector<std::shared_ptr<models::SensorReading>>>
HistoryService::get_readings(
    const common::UUID& sensor_id,
    const std::chrono::system_clock::time_point& from,
    const std::chrono::system_clock::time_point& to,
    int limit) const {

  if (!reading_repo_) {
    return common::Error(common::ErrorCode::INTERNAL_ERROR, "Repository not initialized");
  }

  return reading_repo_->read_by_time_range(sensor_id, from, to, limit);
}

common::Result<std::vector<std::shared_ptr<models::SensorReading>>>
HistoryService::get_readings_last_hour(const common::UUID& sensor_id) const {
  auto now = std::chrono::system_clock::now();
  auto one_hour_ago = now - std::chrono::hours(1);
  return get_readings(sensor_id, one_hour_ago, now);
}

common::Result<std::vector<std::shared_ptr<models::SensorReading>>>
HistoryService::get_readings_last_6_hours(const common::UUID& sensor_id) const {
  auto now = std::chrono::system_clock::now();
  auto six_hours_ago = now - std::chrono::hours(6);
  return get_readings(sensor_id, six_hours_ago, now);
}

common::Result<std::vector<std::shared_ptr<models::SensorReading>>>
HistoryService::get_readings_last_24_hours(const common::UUID& sensor_id) const {
  auto now = std::chrono::system_clock::now();
  auto one_day_ago = now - std::chrono::hours(24);
  return get_readings(sensor_id, one_day_ago, now);
}

common::Result<std::vector<std::shared_ptr<models::SensorReading>>>
HistoryService::get_readings_last_7_days(const common::UUID& sensor_id) const {
  auto now = std::chrono::system_clock::now();
  auto seven_days_ago = now - std::chrono::hours(24 * 7);
  return get_readings(sensor_id, seven_days_ago, now);
}

common::Result<std::vector<std::shared_ptr<models::SensorReading>>>
HistoryService::get_readings_last_30_days(const common::UUID& sensor_id) const {
  auto now = std::chrono::system_clock::now();
  auto thirty_days_ago = now - std::chrono::hours(24 * 30);
  return get_readings(sensor_id, thirty_days_ago, now);
}

common::Result<std::vector<std::shared_ptr<models::Alarm>>>
HistoryService::get_alarm_history(
    const std::chrono::system_clock::time_point& from,
    const std::chrono::system_clock::time_point& to,
    int limit) const {

  if (!alarm_repo_) {
    return common::Error(common::ErrorCode::INTERNAL_ERROR, "Repository not initialized");
  }

  return alarm_repo_->read_history(from, to, limit);
}

common::Result<std::vector<std::shared_ptr<models::Alarm>>>
HistoryService::get_alarm_history_last_7_days() const {
  auto now = std::chrono::system_clock::now();
  auto seven_days_ago = now - std::chrono::hours(24 * 7);
  return get_alarm_history(seven_days_ago, now);
}

common::Result<HistoryService::ReadingStats> HistoryService::get_reading_statistics(
    const common::UUID& sensor_id,
    const std::chrono::system_clock::time_point& from,
    const std::chrono::system_clock::time_point& to) const {

  auto readings_result = get_readings(sensor_id, from, to);
  if (!readings_result.is_ok()) {
    return common::Error(readings_result.error().code(), readings_result.error().message());
  }

  const auto& readings = *readings_result;
  if (readings.empty()) {
    return ReadingStats{};
  }

  ReadingStats stats;
  stats.count = readings.size();
  stats.min_value = readings[0]->value();
  stats.max_value = readings[0]->value();

  float sum = 0.0f;
  for (const auto& reading : readings) {
    if (reading->value() < stats.min_value) {
      stats.min_value = reading->value();
    }
    if (reading->value() > stats.max_value) {
      stats.max_value = reading->value();
    }
    sum += reading->value();
  }

  stats.avg_value = sum / readings.size();
  return stats;
}

} // namespace services
