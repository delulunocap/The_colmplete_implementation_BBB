#pragma once

#include "../common/result.hpp"
#include "../common/uuid.hpp"
#include <cstdint>
#include <memory>
#include <string>

namespace drivers {

class BH1750Driver {
public:
  // BH1750 I2C addresses
  static constexpr uint8_t ADDRESS_LOW = 0x23;   // ADDR pin LOW
  static constexpr uint8_t ADDRESS_HIGH = 0x5C;  // ADDR pin HIGH

  // Operating modes
  enum class Mode : uint8_t {
    POWER_DOWN = 0x00,
    POWER_ON = 0x01,
    RESET = 0x07,
    CONTINUOUS_HIGH_RES = 0x10,
    CONTINUOUS_HIGH_RES2 = 0x11,
    CONTINUOUS_LOW_RES = 0x13,
    ONE_TIME_HIGH_RES = 0x20,
    ONE_TIME_HIGH_RES2 = 0x21,
    ONE_TIME_LOW_RES = 0x23
  };

  explicit BH1750Driver(uint8_t i2c_bus, uint8_t address = ADDRESS_LOW);
  ~BH1750Driver();

  // Initialize sensor: power on, reset, and set mode
  common::Result<void> initialize();

  // Read light intensity in lux (high resolution, 1 lux accuracy)
  common::Result<float> read_lux();

  // Set measurement mode
  common::Result<void> set_mode(Mode mode);

  // Check if sensor is responsive
  common::Result<bool> is_available();

  // Power control
  common::Result<void> power_on();
  common::Result<void> power_down();

  // Reset sensor
  common::Result<void> reset();

private:
  uint8_t i2c_bus_;
  uint8_t address_;
  Mode current_mode_;
  bool initialized_;

  // I2C communication
  common::Result<void> write_command(uint8_t command);
  common::Result<uint16_t> read_raw_value();

  // Conversion helper
  static float convert_to_lux(uint16_t raw_value);
};

} // namespace drivers
