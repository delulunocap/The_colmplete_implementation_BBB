#pragma once

#include "../common/uuid.hpp"
#include <chrono>

namespace models {

enum class ReadingQuality {
  GOOD,
  STALE,
  OUT_OF_RANGE,
  CALIBRATION_PENDING
};

class SensorReading {
public:
  SensorReading(
    const common::UUID& id,
    const common::UUID& sensor_id,
    const std::chrono::system_clock::time_point& timestamp,
    float value,
    ReadingQuality quality = ReadingQuality::GOOD,
    float raw_value = 0.0f
  );

  const common::UUID& id() const { return id_; }
  const common::UUID& sensor_id() const { return sensor_id_; }
  const std::chrono::system_clock::time_point& timestamp() const { return timestamp_; }
  float value() const { return value_; }
  ReadingQuality quality() const { return quality_; }
  float raw_value() const { return raw_value_; }
  const std::chrono::system_clock::time_point& created_at() const { return created_at_; }

  bool is_valid() const;

private:
  common::UUID id_;
  common::UUID sensor_id_;
  std::chrono::system_clock::time_point timestamp_;
  float value_;
  ReadingQuality quality_;
  float raw_value_;
  std::chrono::system_clock::time_point created_at_;
};

} // namespace models
