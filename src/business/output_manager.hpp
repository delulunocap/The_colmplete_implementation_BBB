#pragma once

#include "../common/result.hpp"
#include "../common/uuid.hpp"
#include "../models/output_device.hpp"
#include "../models/rule.hpp"
#include "../hal/i_output_hal.hpp"
#include <memory>
#include <map>

namespace business {

class OutputManager {
public:
  OutputManager();
  ~OutputManager();

  // Register output device with HAL
  common::Result<void> register_output(
    const std::shared_ptr<models::OutputDevice>& output,
    const std::shared_ptr<hal::IOutputHal>& hal);

  // Manual control: Set output state (ON/OFF/TOGGLE)
  common::Result<models::OutputState> set_output_state(
    const common::UUID& output_id,
    models::OutputState desired_state);

  // Rule-triggered control
  common::Result<models::OutputState> execute_rule_action(
    const common::UUID& output_id,
    models::RuleAction action);

  // Get output status
  common::Result<models::OutputState> get_output_state(
    const common::UUID& output_id) const;

  // Get output device
  common::Result<std::shared_ptr<models::OutputDevice>> get_output(
    const common::UUID& output_id) const;

  // Get all outputs
  common::Result<std::vector<std::shared_ptr<models::OutputDevice>>> get_all_outputs() const;

  // Enable/disable output
  common::Result<void> enable_output(const common::UUID& output_id);
  common::Result<void> disable_output(const common::UUID& output_id);

private:
  struct OutputContext {
    std::shared_ptr<models::OutputDevice> output;
    std::shared_ptr<hal::IOutputHal> hal;
  };

  std::map<common::UUID, OutputContext> outputs_;

  // Apply state change via HAL
  common::Result<models::OutputState> apply_state_change(
    const common::UUID& output_id,
    models::OutputState target_state);

  void publish_output_state_changed(
    const common::UUID& output_id,
    models::OutputState old_state,
    models::OutputState new_state);

  void publish_output_fault(
    const common::UUID& output_id,
    const std::string& reason);

  void publish_rule_executed(
    const common::UUID& output_id,
    models::RuleAction action);
};

} // namespace business
