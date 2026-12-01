#include "output_manager.hpp"

namespace business {

OutputManager::OutputManager() {}

OutputManager::~OutputManager() {}

common::Result<void> OutputManager::register_output(
    const std::shared_ptr<models::OutputDevice>& output,
    const std::shared_ptr<hal::IOutputHal>& hal) {

  if (!output || !hal) {
    return common::Error(common::ErrorCode::INVALID_ARGUMENT, "Output or HAL is null");
  }

  if (!output->validate()) {
    return common::Error(common::ErrorCode::INVALID_ARGUMENT, "Output validation failed");
  }

  OutputContext ctx;
  ctx.output = output;
  ctx.hal = hal;

  outputs_[output->id()] = ctx;
  return common::Result<void>();
}

common::Result<models::OutputState> OutputManager::set_output_state(
    const common::UUID& output_id,
    models::OutputState desired_state) {

  auto it = outputs_.find(output_id);
  if (it == outputs_.end()) {
    return common::Error(common::ErrorCode::NOT_FOUND, "Output not found");
  }

  if (!it->second.output->enabled()) {
    return common::Error(common::ErrorCode::INVALID_ARGUMENT, "Output is disabled");
  }

  return apply_state_change(output_id, desired_state);
}

common::Result<models::OutputState> OutputManager::execute_rule_action(
    const common::UUID& output_id,
    models::RuleAction action) {

  auto it = outputs_.find(output_id);
  if (it == outputs_.end()) {
    return common::Error(common::ErrorCode::NOT_FOUND, "Output not found");
  }

  if (!it->second.output->enabled()) {
    return common::Error(common::ErrorCode::INVALID_ARGUMENT, "Output is disabled");
  }

  models::OutputState target_state = models::OutputState::OFF;

  switch (action) {
    case models::RuleAction::ON:
      target_state = models::OutputState::ON;
      break;
    case models::RuleAction::OFF:
      target_state = models::OutputState::OFF;
      break;
    case models::RuleAction::TOGGLE:
      target_state = (it->second.output->state() == models::OutputState::ON) ?
                    models::OutputState::OFF : models::OutputState::ON;
      break;
  }

  auto result = apply_state_change(output_id, target_state);
  if (result.is_ok()) {
    publish_rule_executed(output_id, action);
  }
  return result;
}

common::Result<models::OutputState> OutputManager::get_output_state(
    const common::UUID& output_id) const {

  auto it = outputs_.find(output_id);
  if (it == outputs_.end()) {
    return common::Error(common::ErrorCode::NOT_FOUND, "Output not found");
  }

  return it->second.output->state();
}

common::Result<std::shared_ptr<models::OutputDevice>> OutputManager::get_output(
    const common::UUID& output_id) const {

  auto it = outputs_.find(output_id);
  if (it == outputs_.end()) {
    return common::Error(common::ErrorCode::NOT_FOUND, "Output not found");
  }

  return it->second.output;
}

common::Result<std::vector<std::shared_ptr<models::OutputDevice>>>
OutputManager::get_all_outputs() const {

  std::vector<std::shared_ptr<models::OutputDevice>> result;
  for (const auto& pair : outputs_) {
    result.push_back(pair.second.output);
  }
  return result;
}

common::Result<void> OutputManager::enable_output(const common::UUID& output_id) {
  auto it = outputs_.find(output_id);
  if (it == outputs_.end()) {
    return common::Error(common::ErrorCode::NOT_FOUND, "Output not found");
  }

  it->second.output->set_enabled(true);
  return common::Result<void>();
}

common::Result<void> OutputManager::disable_output(const common::UUID& output_id) {
  auto it = outputs_.find(output_id);
  if (it == outputs_.end()) {
    return common::Error(common::ErrorCode::NOT_FOUND, "Output not found");
  }

  it->second.output->set_enabled(false);
  // Set to safe state when disabled
  it->second.output->set_state(it->second.output->safe_state());
  return common::Result<void>();
}

common::Result<models::OutputState> OutputManager::apply_state_change(
    const common::UUID& output_id,
    models::OutputState target_state) {

  auto it = outputs_.find(output_id);
  if (it == outputs_.end()) {
    return common::Error(common::ErrorCode::NOT_FOUND, "Output not found");
  }

  auto old_state = it->second.output->state();

  // Send command to HAL
  auto hal_result = it->second.hal->set_state(target_state);
  if (!hal_result.is_ok()) {
    it->second.output->set_state(models::OutputState::FAULT);
    publish_output_fault(output_id, hal_result.error().message());
    return common::Error(common::ErrorCode::OUTPUT_COMMAND_FAILED,
                        "Failed to set output state");
  }

  // Verify state change
  auto verify_result = it->second.hal->get_state();
  if (!verify_result.is_ok()) {
    it->second.output->set_state(models::OutputState::FAULT);
    publish_output_fault(output_id, verify_result.error().message());
    return common::Error(common::ErrorCode::OUTPUT_COMMAND_FAILED,
                        "Failed to verify output state");
  }

  models::OutputState actual_state = *verify_result;
  it->second.output->set_state(actual_state);

  if (old_state != actual_state) {
    publish_output_state_changed(output_id, old_state, actual_state);
  }

  return actual_state;
}

void OutputManager::publish_output_state_changed(
    const common::UUID& output_id,
    models::OutputState old_state,
    models::OutputState new_state) {
  // TODO: Publish event to Event Bus
}

void OutputManager::publish_output_fault(
    const common::UUID& output_id,
    const std::string& reason) {
  // TODO: Publish OUTPUT_FAULT alarm event to Event Bus
}

void OutputManager::publish_rule_executed(
    const common::UUID& output_id,
    models::RuleAction action) {
  // TODO: Publish event to Event Bus
}

} // namespace business
