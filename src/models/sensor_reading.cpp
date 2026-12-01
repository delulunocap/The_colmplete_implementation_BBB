#include "sensor_reading.hpp"

namespace models {

SensorReading::SensorReading(
    const common::UUID& id,
    const common::UUID& sensor_id,
    const std::chrono::system_clock::time_point& timestamp,
    float value,
    ReadingQuality quality,
    float raw_value)
    : id_(id), sensor_id_(sensor_id), timestamp_(timestamp), value_(value),
      quality_(quality), raw_value_(raw_value),
      created_at_(std::chrono::system_clock::now()) {}

bool SensorReading::is_valid() const {
  return quality_ == ReadingQuality::GOOD || quality_ == ReadingQuality::STALE;
}

} // namespace models
