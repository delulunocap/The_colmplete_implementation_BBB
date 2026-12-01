#include "control_service.hpp"

namespace services {

ControlService::ControlService(
    std::shared_ptr<repositories::IOutputRepository> output_repo,
    std::shared_ptr<business::OutputManager> output_manager)
    : output_repo_(output_repo), output_manager_(output_manager) {}

common::Result<models::OutputState> ControlService::turn_on(
    const common::UUID& output_id) {
  return output_manager_->set_output_state(output_id, models::OutputState::ON);
}

common::Result<models::OutputState> ControlService::turn_off(
    const common::UUID& output_id) {
  return output_manager_->set_output_state(output_id, models::OutputState::OFF);
}

common::Result<models::OutputState> ControlService::toggle(
    const common::UUID& output_id) {

  auto state_result = output_manager_->get_output_state(output_id);
  if (!state_result.is_ok()) {
    return common::Error(state_result.error().code(), state_result.error().message());
  }

  auto current_state = *state_result;
  models::OutputState target = (current_state == models::OutputState::ON) ?
                               models::OutputState::OFF : models::OutputState::ON;

  return output_manager_->set_output_state(output_id, target);
}

common::Result<models::OutputState> ControlService::execute_rule(
    const common::UUID& output_id,
    models::RuleAction action) {
  return output_manager_->execute_rule_action(output_id, action);
}

common::Result<models::OutputState> ControlService::get_output_state(
    const common::UUID& output_id) const {
  return output_manager_->get_output_state(output_id);
}

common::Result<std::vector<std::shared_ptr<models::OutputDevice>>>
ControlService::get_all_outputs() const {
  return output_manager_->get_all_outputs();
}

common::Result<void> ControlService::enable_output(
    const common::UUID& output_id) {
  return output_manager_->enable_output(output_id);
}

common::Result<void> ControlService::disable_output(
    const common::UUID& output_id) {
  return output_manager_->disable_output(output_id);
}

common::Result<std::shared_ptr<models::OutputDevice>> ControlService::create_output(
    const std::string& name,
    models::OutputType type,
    models::OutputState safe_state) {

  auto output = std::make_shared<models::OutputDevice>(
    common::UUID::generate(),
    name,
    type,
    true,  // enabled
    models::OutputState::OFF,  // initial state
    safe_state
  );

  if (!output->validate()) {
    return common::Error(common::ErrorCode::INVALID_ARGUMENT, "Output validation failed");
  }

  // TODO: Save to repository
  return output;
}

} // namespace services
