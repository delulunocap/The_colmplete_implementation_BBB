#pragma once

#include "../common/result.hpp"
#include "../models/sensor.hpp"
#include <memory>
#include <string>

namespace hal {

class ISensorHal {
public:
  virtual ~ISensorHal() = default;

  virtual common::Result<void> open(const std::string& device_address) = 0;
  virtual common::Result<void> close() = 0;
  virtual common::Result<bool> is_connected() = 0;

  virtual common::Result<float> read_value() = 0;
  virtual common::Result<float> read_raw_value() = 0;

  virtual common::Result<void> configure(const std::string& config) = 0;
  virtual common::Result<std::string> get_status() = 0;

  virtual common::Result<void> calibrate(float offset) = 0;
};

} // namespace hal
