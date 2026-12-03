#pragma once

#include "../common/result.hpp"
#include "../models/sensor.hpp"
#include "../models/sensor_reading.hpp"
#include "../models/alarm.hpp"
#include "../models/output_device.hpp"
#include <memory>
#include <vector>
#include <unordered_map>
#include <mutex>
#include <shared_mutex>

namespace application {

class ReadModel {
 public:
  ReadModel();
  ~ReadModel();

  std::vector<std::shared_ptr<models::Sensor>> get_sensors() const;
  std::vector<std::shared_ptr<models::SensorReading>> get_latest_readings()
      const;
  std::vector<std::shared_ptr<models::Alarm>> get_active_alarms() const;
  std::vector<std::shared_ptr<models::OutputDevice>> get_outputs() const;

  common::Result<void> update_sensor(
      const std::shared_ptr<models::Sensor>& sensor);
  common::Result<void> update_reading(
      const std::shared_ptr<models::SensorReading>& reading);
  common::Result<void> update_alarm(
      const std::shared_ptr<models::Alarm>& alarm);
  common::Result<void> update_output(
      const std::shared_ptr<models::OutputDevice>& output);

  common::Result<void> clear_cache();

 private:
  std::unordered_map<std::string, std::shared_ptr<models::Sensor>> sensors_;
  std::unordered_map<std::string, std::shared_ptr<models::SensorReading>>
      latest_readings_;
  std::unordered_map<std::string, std::shared_ptr<models::Alarm>> alarms_;
  std::unordered_map<std::string, std::shared_ptr<models::OutputDevice>>
      outputs_;

  mutable std::shared_mutex cache_lock_;
};

}  // namespace application
