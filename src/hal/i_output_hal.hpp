#pragma once

#include "../common/result.hpp"
#include "../models/output_device.hpp"
#include <memory>
#include <string>

namespace hal {

class IOutputHal {
public:
  virtual ~IOutputHal() = default;

  virtual common::Result<void> open(const std::string& device_address) = 0;
  virtual common::Result<void> close() = 0;
  virtual common::Result<bool> is_connected() = 0;

  virtual common::Result<void> set_state(models::OutputState state) = 0;
  virtual common::Result<models::OutputState> get_state() = 0;

  virtual common::Result<void> configure(const std::string& config) = 0;
  virtual common::Result<std::string> get_status() = 0;

  virtual common::Result<void> set_safe_state(models::OutputState safe_state) = 0;
};

} // namespace hal
