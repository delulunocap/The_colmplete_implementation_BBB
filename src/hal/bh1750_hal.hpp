#pragma once

#include "i_sensor_hal.hpp"
#include "../drivers/bh1750_driver.hpp"
#include <memory>

namespace hal {

class BH1750HAL : public ISensorHal {
public:
  explicit BH1750HAL(uint8_t i2c_bus = 1, uint8_t address = 0x23);
  ~BH1750HAL() override;

  common::Result<void> open(const std::string& device_address) override;
  common::Result<void> close() override;
  common::Result<bool> is_connected() override;

  common::Result<float> read_value() override;
  common::Result<float> read_raw_value() override;

  common::Result<void> configure(const std::string& config) override;
  common::Result<std::string> get_status() override;

  common::Result<void> calibrate(float offset) override;

private:
  std::unique_ptr<drivers::BH1750Driver> driver_;
  uint8_t i2c_bus_;
  uint8_t address_;
  bool connected_;
};

} // namespace hal
