#include "sensor.hpp"

namespace models {

Sensor::Sensor(
    const common::UUID& id,
    const std::string& name,
    SensorType type,
    const std::string& unit,
    int polling_interval_ms,
    const std::string& hal_device_address)
    : id_(id),
      name_(name),
      type_(type),
      unit_(unit),
      polling_interval_ms_(polling_interval_ms >= 100 ? polling_interval_ms : 100),
      status_(SensorStatus::UNKNOWN),
      enabled_(false),
      hal_device_address_(hal_device_address),
      calibration_offset_(0.0f),
      created_at_(std::chrono::system_clock::now()),
      updated_at_(std::chrono::system_clock::now()) {}

bool Sensor::validate() const {
  if (name_.empty() || name_.length() > 255) return false;
  if (unit_.length() > 50) return false;
  if (polling_interval_ms_ < 100) return false;
  return true;
}

} // namespace models
