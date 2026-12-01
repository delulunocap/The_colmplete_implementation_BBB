#include "sensor_manager.hpp"

namespace business {

SensorManager::SensorManager() {}

SensorManager::~SensorManager() {}

common::Result<void> SensorManager::register_sensor(
    const std::shared_ptr<models::Sensor>& sensor,
    const std::shared_ptr<hal::ISensorHal>& hal) {
  if (!sensor || !hal) {
    return common::Error(common::ErrorCode::INVALID_ARGUMENT, "Sensor or HAL is null");
  }

  if (!sensor->validate()) {
    return common::Error(common::ErrorCode::SENSOR_INVALID_CONFIG, "Sensor validation failed");
  }

  SensorContext ctx;
  ctx.sensor = sensor;
  ctx.hal = hal;
  ctx.last_poll_time = std::chrono::system_clock::now();

  sensors_[sensor->id()] = ctx;
  return common::Result<void>();
}

common::Result<void> SensorManager::enable_sensor(const common::UUID& sensor_id) {
  auto it = sensors_.find(sensor_id);
  if (it == sensors_.end()) {
    return common::Error(common::ErrorCode::SENSOR_NOT_FOUND, "Sensor not found");
  }

  it->second.sensor->set_enabled(true);
  return common::Result<void>();
}

common::Result<void> SensorManager::disable_sensor(const common::UUID& sensor_id) {
  auto it = sensors_.find(sensor_id);
  if (it == sensors_.end()) {
    return common::Error(common::ErrorCode::SENSOR_NOT_FOUND, "Sensor not found");
  }

  it->second.sensor->set_enabled(false);
  return common::Result<void>();
}

common::Result<std::shared_ptr<models::SensorReading>> SensorManager::poll_sensor(
    const common::UUID& sensor_id) {
  auto it = sensors_.find(sensor_id);
  if (it == sensors_.end()) {
    return common::Error(common::ErrorCode::SENSOR_NOT_FOUND, "Sensor not found");
  }

  auto& ctx = it->second;
  if (!ctx.sensor->enabled()) {
    return common::Error(common::ErrorCode::SENSOR_INVALID_CONFIG, "Sensor is disabled");
  }

  auto hal_result = ctx.hal->read_value();
  if (!hal_result.is_ok()) {
    handle_poll_failure(sensor_id);
    return common::Error(common::ErrorCode::SENSOR_POLL_FAILED, hal_result.error().message());
  }

  float value = *hal_result;
  handle_poll_result(sensor_id, value);

  auto reading = std::make_shared<models::SensorReading>(
    common::UUID::generate(),
    sensor_id,
    std::chrono::system_clock::now(),
    value,
    models::ReadingQuality::GOOD
  );

  publish_sensor_reading_captured(reading);
  return reading;
}

common::Result<void> SensorManager::handle_poll_result(
    const common::UUID& sensor_id,
    float value) {
  auto it = sensors_.find(sensor_id);
  if (it == sensors_.end()) {
    return common::Error(common::ErrorCode::SENSOR_NOT_FOUND, "Sensor not found");
  }

  auto& ctx = it->second;

  // Reset failure counter on successful read
  if (ctx.consecutive_failures > 0) {
    ctx.consecutive_failures = 0;
  }

  // Transition back to ONLINE if was offline
  if (ctx.sensor->status() == models::SensorStatus::OFFLINE) {
    transition_to_online(sensor_id);
  }

  ctx.last_poll_time = std::chrono::system_clock::now();
  return common::Result<void>();
}

common::Result<void> SensorManager::handle_poll_failure(
    const common::UUID& sensor_id) {
  auto it = sensors_.find(sensor_id);
  if (it == sensors_.end()) {
    return common::Error(common::ErrorCode::SENSOR_NOT_FOUND, "Sensor not found");
  }

  auto& ctx = it->second;
  ctx.consecutive_failures++;

  publish_sensor_poll_failed(sensor_id, ctx.consecutive_failures);

  // After 3 consecutive failures, mark as OFFLINE
  if (ctx.consecutive_failures >= MAX_CONSECUTIVE_FAILURES) {
    transition_to_offline(sensor_id);
    publish_sensor_offline_alarm(sensor_id);
  }

  return common::Result<void>();
}

common::Result<std::shared_ptr<models::Sensor>> SensorManager::get_sensor(
    const common::UUID& sensor_id) const {
  auto it = sensors_.find(sensor_id);
  if (it == sensors_.end()) {
    return common::Error(common::ErrorCode::SENSOR_NOT_FOUND, "Sensor not found");
  }
  return it->second.sensor;
}

common::Result<std::vector<std::shared_ptr<models::Sensor>>> SensorManager::get_all_sensors() const {
  std::vector<std::shared_ptr<models::Sensor>> result;
  for (const auto& pair : sensors_) {
    result.push_back(pair.second.sensor);
  }
  return result;
}

void SensorManager::transition_to_offline(const common::UUID& sensor_id) {
  auto it = sensors_.find(sensor_id);
  if (it == sensors_.end()) return;

  auto old_status = it->second.sensor->status();
  it->second.sensor->set_status(models::SensorStatus::OFFLINE);
  publish_sensor_status_changed(sensor_id, old_status, models::SensorStatus::OFFLINE);
}

void SensorManager::transition_to_online(const common::UUID& sensor_id) {
  auto it = sensors_.find(sensor_id);
  if (it == sensors_.end()) return;

  auto old_status = it->second.sensor->status();
  it->second.sensor->set_status(models::SensorStatus::ONLINE);
  publish_sensor_status_changed(sensor_id, old_status, models::SensorStatus::ONLINE);
}

void SensorManager::transition_to_error(const common::UUID& sensor_id) {
  auto it = sensors_.find(sensor_id);
  if (it == sensors_.end()) return;

  auto old_status = it->second.sensor->status();
  it->second.sensor->set_status(models::SensorStatus::ERROR);
  publish_sensor_status_changed(sensor_id, old_status, models::SensorStatus::ERROR);
}

void SensorManager::publish_sensor_status_changed(
    const common::UUID& sensor_id,
    models::SensorStatus old_status,
    models::SensorStatus new_status) {
  // TODO: Publish event to Event Bus
}

void SensorManager::publish_sensor_reading_captured(
    const std::shared_ptr<models::SensorReading>& reading) {
  // TODO: Publish event to Event Bus
}

void SensorManager::publish_sensor_poll_failed(
    const common::UUID& sensor_id,
    int failure_count) {
  // TODO: Publish event to Event Bus
}

void SensorManager::publish_sensor_offline_alarm(const common::UUID& sensor_id) {
  // TODO: Publish alarm event to Event Bus
}

} // namespace business
