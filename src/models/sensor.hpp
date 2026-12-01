#pragma once

#include "../common/uuid.hpp"
#include <string>
#include <chrono>

namespace models {

enum class SensorType {
  TEMPERATURE,
  HUMIDITY,
  PRESSURE,
  LIGHT,
  MOTION,
  PROXIMITY,
  CUSTOM
};

enum class SensorStatus {
  UNKNOWN,
  ONLINE,
  OFFLINE,
  ERROR,
  DISABLED
};

class Sensor {
public:
  Sensor(
    const common::UUID& id,
    const std::string& name,
    SensorType type,
    const std::string& unit,
    int polling_interval_ms,
    const std::string& hal_device_address = ""
  );

  // Getters
  const common::UUID& id() const { return id_; }
  const std::string& name() const { return name_; }
  SensorType type() const { return type_; }
  const std::string& unit() const { return unit_; }
  int polling_interval_ms() const { return polling_interval_ms_; }
  SensorStatus status() const { return status_; }
  bool enabled() const { return enabled_; }
  const std::string& hal_device_address() const { return hal_device_address_; }
  float calibration_offset() const { return calibration_offset_; }
  const std::chrono::system_clock::time_point& created_at() const { return created_at_; }
  const std::chrono::system_clock::time_point& updated_at() const { return updated_at_; }

  // Setters
  void set_status(SensorStatus status) { status_ = status; }
  void set_enabled(bool enabled) { enabled_ = enabled; }
  void set_calibration_offset(float offset) { calibration_offset_ = offset; }
  void set_polling_interval_ms(int interval) {
    if (interval >= 100) {
      polling_interval_ms_ = interval;
    }
  }

  // Validation
  bool validate() const;

private:
  common::UUID id_;
  std::string name_;
  SensorType type_;
  std::string unit_;
  int polling_interval_ms_;  // Minimum 100ms
  SensorStatus status_;
  bool enabled_;
  std::string hal_device_address_;
  float calibration_offset_;
  std::chrono::system_clock::time_point created_at_;
  std::chrono::system_clock::time_point updated_at_;
};

} // namespace models
