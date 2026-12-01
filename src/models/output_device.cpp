#include "output_device.hpp"

namespace models {

OutputDevice::OutputDevice(
    const common::UUID& id,
    const std::string& name,
    OutputType type,
    bool enabled,
    OutputState state,
    OutputState safe_state)
    : id_(id), name_(name), type_(type), enabled_(enabled),
      state_(state), safe_state_(safe_state),
      created_at_(std::chrono::system_clock::now()),
      updated_at_(std::chrono::system_clock::now()) {}

void OutputDevice::set_state(OutputState state) {
  state_ = state;
  updated_at_ = std::chrono::system_clock::now();
}

void OutputDevice::set_enabled(bool enabled) {
  enabled_ = enabled;
  updated_at_ = std::chrono::system_clock::now();
}

void OutputDevice::set_hal_device_address(const std::string& address) {
  hal_device_address_ = address;
  updated_at_ = std::chrono::system_clock::now();
}

bool OutputDevice::validate() const {
  return !name_.empty() && name_.length() <= 255;
}

} // namespace models
