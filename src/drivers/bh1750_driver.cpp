#include "bh1750_driver.hpp"
#include "../common/logger.hpp"
#include <thread>
#include <chrono>
#include <fcntl.h>
#include <unistd.h>
#include <sys/ioctl.h>
#include <linux/i2c-dev.h>

namespace drivers {

BH1750Driver::BH1750Driver(uint8_t i2c_bus, uint8_t address)
    : i2c_bus_(i2c_bus),
      address_(address),
      current_mode_(Mode::CONTINUOUS_HIGH_RES),
      initialized_(false) {

  common::Logger::info("BH1750",
    "BH1750 driver created: bus=" + std::to_string(i2c_bus) +
    " addr=0x" + std::to_string(address));
}

BH1750Driver::~BH1750Driver() {
  if (initialized_) {
    power_down();
  }
}

common::Result<void> BH1750Driver::initialize() {
  if (initialized_) {
    return common::Result<void>();
  }

  // Check sensor availability
  auto available = is_available();
  if (!available.is_ok()) {
    return common::Error(common::ErrorCode::HAL_DEVICE_NOT_FOUND,
      "BH1750 sensor not found on I2C bus " + std::to_string(i2c_bus_) +
      " at address 0x" + std::to_string(address_));
  }

  // Power on
  auto power_result = power_on();
  if (!power_result.is_ok()) {
    return power_result;
  }

  // Reset
  auto reset_result = reset();
  if (!reset_result.is_ok()) {
    return reset_result;
  }

  // Set to continuous high resolution mode
  auto mode_result = set_mode(Mode::CONTINUOUS_HIGH_RES);
  if (!mode_result.is_ok()) {
    return mode_result;
  }

  initialized_ = true;
  common::Logger::info("BH1750", "BH1750 sensor initialized successfully");

  return common::Result<void>();
}

common::Result<float> BH1750Driver::read_lux() {
  if (!initialized_) {
    return common::Error(common::ErrorCode::SENSOR_OFFLINE,
      "BH1750 sensor not initialized");
  }

  // Wait for measurement to complete (depends on mode)
  // High resolution mode typically takes 120ms
  std::this_thread::sleep_for(std::chrono::milliseconds(120));

  auto raw_result = read_raw_value();
  if (!raw_result.is_ok()) {
    return common::Error(raw_result.error().code(), raw_result.error().message());
  }

  float lux = convert_to_lux(*raw_result);

  common::Logger::debug("BH1750",
    "Light intensity: " + std::to_string(lux) + " lux");

  return lux;
}

common::Result<void> BH1750Driver::set_mode(Mode mode) {
  auto result = write_command(static_cast<uint8_t>(mode));
  if (result.is_ok()) {
    current_mode_ = mode;
  }
  return result;
}

common::Result<bool> BH1750Driver::is_available() {
  // Try to open I2C device
  std::string i2c_device = "/dev/i2c-" + std::to_string(i2c_bus_);

  int file = open(i2c_device.c_str(), O_RDWR);
  if (file < 0) {
    common::Logger::warn("BH1750",
      "Cannot open I2C device: " + i2c_device);
    return false;
  }

  // Set slave address
  if (ioctl(file, I2C_SLAVE, address_) < 0) {
    close(file);
    common::Logger::warn("BH1750",
      "Cannot set I2C slave address 0x" + std::to_string(address_));
    return false;
  }

  // Try to read a byte (ping the device)
  uint8_t buf[2];
  int result = read(file, buf, 1);

  close(file);

  if (result < 0) {
    common::Logger::warn("BH1750",
      "Sensor not responding at address 0x" + std::to_string(address_));
    return false;
  }

  common::Logger::debug("BH1750",
    "Sensor found at address 0x" + std::to_string(address_));

  return true;
}

common::Result<void> BH1750Driver::power_on() {
  return write_command(static_cast<uint8_t>(Mode::POWER_ON));
}

common::Result<void> BH1750Driver::power_down() {
  return write_command(static_cast<uint8_t>(Mode::POWER_DOWN));
}

common::Result<void> BH1750Driver::reset() {
  return write_command(static_cast<uint8_t>(Mode::RESET));
}

common::Result<void> BH1750Driver::write_command(uint8_t command) {
  std::string i2c_device = "/dev/i2c-" + std::to_string(i2c_bus_);

  int file = open(i2c_device.c_str(), O_RDWR);
  if (file < 0) {
    return common::Error(common::ErrorCode::HAL_INTERFACE_ERROR,
      "Cannot open I2C device: " + i2c_device);
  }

  if (ioctl(file, I2C_SLAVE, address_) < 0) {
    close(file);
    return common::Error(common::ErrorCode::HAL_INTERFACE_ERROR,
      "Cannot set I2C slave address");
  }

  if (write(file, &command, 1) != 1) {
    close(file);
    return common::Error(common::ErrorCode::HAL_INTERFACE_ERROR,
      "Failed to write command to BH1750");
  }

  close(file);
  return common::Result<void>();
}

common::Result<uint16_t> BH1750Driver::read_raw_value() {
  std::string i2c_device = "/dev/i2c-" + std::to_string(i2c_bus_);

  int file = open(i2c_device.c_str(), O_RDWR);
  if (file < 0) {
    return common::Error(common::ErrorCode::HAL_INTERFACE_ERROR,
      "Cannot open I2C device: " + i2c_device);
  }

  if (ioctl(file, I2C_SLAVE, address_) < 0) {
    close(file);
    return common::Error(common::ErrorCode::HAL_INTERFACE_ERROR,
      "Cannot set I2C slave address");
  }

  uint8_t buf[2];
  if (read(file, buf, 2) != 2) {
    close(file);
    return common::Error(common::ErrorCode::HAL_INTERFACE_ERROR,
      "Failed to read from BH1750");
  }

  close(file);

  // BH1750 returns 16-bit value: MSB first, then LSB
  uint16_t raw_value = ((uint16_t)buf[0] << 8) | buf[1];

  return raw_value;
}

float BH1750Driver::convert_to_lux(uint16_t raw_value) {
  // BH1750 returns raw illuminance value
  // For high resolution mode: 1 count = 1 lux
  // Resolution factor: 1.2 (typical)

  if (raw_value == 0) {
    return 0.0f;
  }

  // Standard conversion: raw value / 1.2 for high resolution
  float lux = static_cast<float>(raw_value) / 1.2f;

  return lux;
}

} // namespace drivers
