#pragma once

#include "../common/uuid.hpp"
#include <string>
#include <chrono>

namespace models {

enum class OutputType {
  RELAY,
  DIGITAL_OUTPUT,
  PWM_OUTPUT,
  LED,
  BUZZER,
  MOTOR
};

enum class OutputState {
  UNKNOWN,
  OFF,
  ON,
  FAULT,
  DISABLED
};

enum class ConnectionInterface {
  GPIO,
  I2C,
  SPI,
  UART,
  PWM
};

class OutputDevice {
public:
  OutputDevice(
    const common::UUID& id,
    const std::string& name,
    OutputType type,
    bool enabled = true,
    OutputState state = OutputState::OFF,
    OutputState safe_state = OutputState::OFF
  );

  const common::UUID& id() const { return id_; }
  const std::string& name() const { return name_; }
  OutputType type() const { return type_; }
  bool enabled() const { return enabled_; }
  OutputState state() const { return state_; }
  OutputState safe_state() const { return safe_state_; }
  const std::string& hal_device_address() const { return hal_device_address_; }
  const std::chrono::system_clock::time_point& created_at() const { return created_at_; }
  const std::chrono::system_clock::time_point& updated_at() const { return updated_at_; }

  void set_state(OutputState state);
  void set_enabled(bool enabled);
  void set_hal_device_address(const std::string& address);

  bool validate() const;

private:
  common::UUID id_;
  std::string name_;
  OutputType type_;
  bool enabled_;
  OutputState state_;
  OutputState safe_state_;
  std::string hal_device_address_;
  std::chrono::system_clock::time_point created_at_;
  std::chrono::system_clock::time_point updated_at_;
};

} // namespace models
