#pragma once

#include "../common/result.hpp"
#include "../common/uuid.hpp"
#include "../models/sensor.hpp"
#include "../models/sensor_reading.hpp"
#include "../hal/i_sensor_hal.hpp"
#include <memory>
#include <map>
#include <chrono>

namespace business {

class SensorManager {
public:
  SensorManager();
  ~SensorManager();

  common::Result<void> register_sensor(
    const std::shared_ptr<models::Sensor>& sensor,
    const std::shared_ptr<hal::ISensorHal>& hal);

  common::Result<void> enable_sensor(const common::UUID& sensor_id);
  common::Result<void> disable_sensor(const common::UUID& sensor_id);

  common::Result<std::shared_ptr<models::SensorReading>> poll_sensor(
    const common::UUID& sensor_id);

  common::Result<void> handle_poll_result(
    const common::UUID& sensor_id,
    float value);

  common::Result<void> handle_poll_failure(
    const common::UUID& sensor_id);

  common::Result<std::shared_ptr<models::Sensor>> get_sensor(
    const common::UUID& sensor_id) const;

  common::Result<std::vector<std::shared_ptr<models::Sensor>>> get_all_sensors() const;

private:
  struct SensorContext {
    std::shared_ptr<models::Sensor> sensor;
    std::shared_ptr<hal::ISensorHal> hal;
    int consecutive_failures = 0;
    std::chrono::system_clock::time_point last_poll_time;
  };

  std::map<common::UUID, SensorContext> sensors_;

  static constexpr int MAX_CONSECUTIVE_FAILURES = 3;
  static constexpr auto FAILURE_RESET_TIMEOUT = std::chrono::seconds(60);

  void transition_to_offline(const common::UUID& sensor_id);
  void transition_to_online(const common::UUID& sensor_id);
  void transition_to_error(const common::UUID& sensor_id);

  void publish_sensor_status_changed(
    const common::UUID& sensor_id,
    models::SensorStatus old_status,
    models::SensorStatus new_status);

  void publish_sensor_reading_captured(
    const std::shared_ptr<models::SensorReading>& reading);

  void publish_sensor_poll_failed(
    const common::UUID& sensor_id,
    int failure_count);

  void publish_sensor_offline_alarm(const common::UUID& sensor_id);
};

} // namespace business
