#include "bh1750_hal.hpp"
#include "../common/logger.hpp"

namespace hal {

BH1750HAL::BH1750HAL(uint8_t i2c_bus, uint8_t address)
    : driver_(std::make_unique<drivers::BH1750Driver>(i2c_bus, address)),
      i2c_bus_(i2c_bus),
      address_(address),
      connected_(false) {
}

BH1750HAL::~BH1750HAL() {
  if (connected_) {
    close();
  }
}

common::Result<void> BH1750HAL::open(const std::string& device_address) {
  if (!driver_) {
    return common::Error(common::ErrorCode::HAL_INTERFACE_ERROR,
      "BH1750 driver not initialized");
  }

  auto result = driver_->initialize();
  if (result.is_ok()) {
    connected_ = true;
  }
  return result;
}

common::Result<void> BH1750HAL::close() {
  if (!driver_) {
    return common::Error(common::ErrorCode::HAL_INTERFACE_ERROR,
      "BH1750 driver not initialized");
  }

  auto result = driver_->power_down();
  if (result.is_ok()) {
    connected_ = false;
  }
  return result;
}

common::Result<bool> BH1750HAL::is_connected() {
  return connected_;
}

common::Result<float> BH1750HAL::read_value() {
  if (!connected_ || !driver_) {
    return common::Error(common::ErrorCode::HAL_INTERFACE_ERROR,
      "BH1750 sensor not connected");
  }

  return driver_->read_lux();
}

common::Result<float> BH1750HAL::read_raw_value() {
  if (!connected_ || !driver_) {
    return common::Error(common::ErrorCode::HAL_INTERFACE_ERROR,
      "BH1750 sensor not connected");
  }

  auto raw_result = driver_->read_lux();
  if (raw_result.is_ok()) {
    return *raw_result * 1.2f;
  }
  return common::Error(raw_result.error().code(),
    raw_result.error().message());
}

common::Result<void> BH1750HAL::configure(const std::string& config) {
  if (!driver_) {
    return common::Error(common::ErrorCode::HAL_INTERFACE_ERROR,
      "BH1750 driver not initialized");
  }

  common::Logger::info("BH1750", "Configuration request: " + config);
  return common::Result<void>();
}

common::Result<std::string> BH1750HAL::get_status() {
  if (!driver_) {
    return common::Error(common::ErrorCode::HAL_INTERFACE_ERROR,
      "BH1750 driver not initialized");
  }

  std::string status = "BH1750 HAL - Bus: " + std::to_string(i2c_bus_) +
    ", Address: 0x" + std::to_string(address_) +
    ", Connected: " + (connected_ ? "yes" : "no");

  return status;
}

common::Result<void> BH1750HAL::calibrate(float offset) {
  common::Logger::info("BH1750",
    "Calibration offset: " + std::to_string(offset));
  return common::Result<void>();
}

} // namespace hal
