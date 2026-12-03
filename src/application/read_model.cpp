#include "read_model.hpp"
#include "../common/logger.hpp"

namespace application {

ReadModel::ReadModel() {
  common::Logger::debug("ReadModel initialized (atomic snapshot cache)");
}

ReadModel::~ReadModel() {}

std::vector<std::shared_ptr<models::Sensor>> ReadModel::get_sensors() const {
  std::shared_lock<std::shared_mutex> lock(cache_lock_);
  std::vector<std::shared_ptr<models::Sensor>> result;
  for (const auto& [id, sensor] : sensors_) {
    result.push_back(sensor);
  }
  return result;
}

std::vector<std::shared_ptr<models::SensorReading>>
ReadModel::get_latest_readings() const {
  std::shared_lock<std::shared_mutex> lock(cache_lock_);
  std::vector<std::shared_ptr<models::SensorReading>> result;
  for (const auto& [id, reading] : latest_readings_) {
    result.push_back(reading);
  }
  return result;
}

std::vector<std::shared_ptr<models::Alarm>>
ReadModel::get_active_alarms() const {
  std::shared_lock<std::shared_mutex> lock(cache_lock_);
  std::vector<std::shared_ptr<models::Alarm>> result;
  for (const auto& [id, alarm] : alarms_) {
    result.push_back(alarm);
  }
  return result;
}

std::vector<std::shared_ptr<models::OutputDevice>>
ReadModel::get_outputs() const {
  std::shared_lock<std::shared_mutex> lock(cache_lock_);
  std::vector<std::shared_ptr<models::OutputDevice>> result;
  for (const auto& [id, output] : outputs_) {
    result.push_back(output);
  }
  return result;
}

common::Result<void> ReadModel::update_sensor(
    const std::shared_ptr<models::Sensor>& sensor) {
  if (!sensor) {
    return common::Error(common::ErrorCode::INVALID_ARGUMENT,
                         "Sensor cannot be null");
  }
  std::unique_lock<std::shared_mutex> lock(cache_lock_);
  sensors_[sensor->id().to_string()] = sensor;
  return common::Result<void>();
}

common::Result<void> ReadModel::update_reading(
    const std::shared_ptr<models::SensorReading>& reading) {
  if (!reading) {
    return common::Error(common::ErrorCode::INVALID_ARGUMENT,
                         "Reading cannot be null");
  }
  std::unique_lock<std::shared_mutex> lock(cache_lock_);
  latest_readings_[reading->id().to_string()] = reading;
  return common::Result<void>();
}

common::Result<void> ReadModel::update_alarm(
    const std::shared_ptr<models::Alarm>& alarm) {
  if (!alarm) {
    return common::Error(common::ErrorCode::INVALID_ARGUMENT,
                         "Alarm cannot be null");
  }
  std::unique_lock<std::shared_mutex> lock(cache_lock_);
  alarms_[alarm->id().to_string()] = alarm;
  return common::Result<void>();
}

common::Result<void> ReadModel::update_output(
    const std::shared_ptr<models::OutputDevice>& output) {
  if (!output) {
    return common::Error(common::ErrorCode::INVALID_ARGUMENT,
                         "Output cannot be null");
  }
  std::unique_lock<std::shared_mutex> lock(cache_lock_);
  outputs_[output->id().to_string()] = output;
  return common::Result<void>();
}

common::Result<void> ReadModel::clear_cache() {
  std::unique_lock<std::shared_mutex> lock(cache_lock_);
  sensors_.clear();
  latest_readings_.clear();
  alarms_.clear();
  outputs_.clear();
  common::Logger::debug("ReadModel cache cleared");
  return common::Result<void>();
}

}  // namespace application
