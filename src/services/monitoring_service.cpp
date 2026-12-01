#include "monitoring_service.hpp"

namespace services {

MonitoringService::MonitoringService(
    std::shared_ptr<repositories::ISensorRepository> sensor_repo,
    std::shared_ptr<repositories::IReadingRepository> reading_repo,
    std::shared_ptr<business::SensorManager> sensor_manager)
    : sensor_repo_(sensor_repo),
      reading_repo_(reading_repo),
      sensor_manager_(sensor_manager) {}

common::Result<std::vector<std::shared_ptr<models::Sensor>>>
MonitoringService::get_all_sensors() const {
  if (!sensor_repo_) {
    return common::Error(common::ErrorCode::INTERNAL_ERROR, "Sensor repository not initialized");
  }
  return sensor_repo_->read_all();
}

common::Result<std::shared_ptr<models::Sensor>>
MonitoringService::get_sensor(const common::UUID& sensor_id) const {
  if (!sensor_repo_) {
    return common::Error(common::ErrorCode::INTERNAL_ERROR, "Sensor repository not initialized");
  }
  return sensor_repo_->read(sensor_id);
}

common::Result<std::vector<std::shared_ptr<models::SensorReading>>>
MonitoringService::get_sensor_readings(
    const common::UUID& sensor_id,
    int limit,
    int offset) const {
  if (!reading_repo_) {
    return common::Error(common::ErrorCode::INTERNAL_ERROR, "Reading repository not initialized");
  }
  return reading_repo_->read_by_sensor(sensor_id, limit, offset);
}

common::Result<std::vector<std::shared_ptr<models::SensorReading>>>
MonitoringService::get_readings_by_time_range(
    const common::UUID& sensor_id,
    const std::chrono::system_clock::time_point& from,
    const std::chrono::system_clock::time_point& to,
    int limit) const {
  if (!reading_repo_) {
    return common::Error(common::ErrorCode::INTERNAL_ERROR, "Reading repository not initialized");
  }
  return reading_repo_->read_by_time_range(sensor_id, from, to, limit);
}

common::Result<std::shared_ptr<models::SensorReading>>
MonitoringService::get_latest_reading(const common::UUID& sensor_id) const {
  if (!reading_repo_) {
    return common::Error(common::ErrorCode::INTERNAL_ERROR, "Reading repository not initialized");
  }
  return reading_repo_->read_latest(sensor_id);
}

common::Result<models::SensorStatus>
MonitoringService::get_sensor_status(const common::UUID& sensor_id) const {
  if (!sensor_manager_) {
    return common::Error(common::ErrorCode::INTERNAL_ERROR, "Sensor manager not initialized");
  }

  auto sensor_result = sensor_manager_->get_sensor(sensor_id);
  if (!sensor_result.is_ok()) {
    return common::Error(sensor_result.error().code(), sensor_result.error().message());
  }

  return sensor_result.value()->status();
}

common::Result<void>
MonitoringService::enable_sensor(const common::UUID& sensor_id) {
  if (!sensor_manager_) {
    return common::Error(common::ErrorCode::INTERNAL_ERROR, "Sensor manager not initialized");
  }
  return sensor_manager_->enable_sensor(sensor_id);
}

common::Result<void>
MonitoringService::disable_sensor(const common::UUID& sensor_id) {
  if (!sensor_manager_) {
    return common::Error(common::ErrorCode::INTERNAL_ERROR, "Sensor manager not initialized");
  }
  return sensor_manager_->disable_sensor(sensor_id);
}

} // namespace services
