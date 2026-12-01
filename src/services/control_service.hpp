#pragma once

#include "../common/result.hpp"
#include "../common/uuid.hpp"
#include "../models/output_device.hpp"
#include "../models/rule.hpp"
#include "../business/output_manager.hpp"
#include "../repositories/i_output_repository.hpp"
#include <memory>
#include <vector>

namespace services {

class ControlService {
public:
  ControlService(
    std::shared_ptr<repositories::IOutputRepository> output_repo,
    std::shared_ptr<business::OutputManager> output_manager);

  // Manual control operations
  common::Result<models::OutputState> turn_on(const common::UUID& output_id);
  common::Result<models::OutputState> turn_off(const common::UUID& output_id);
  common::Result<models::OutputState> toggle(const common::UUID& output_id);

  // Rule-triggered control
  common::Result<models::OutputState> execute_rule(
    const common::UUID& output_id,
    models::RuleAction action);

  // Get output status
  common::Result<models::OutputState> get_output_state(
    const common::UUID& output_id) const;

  // Get all outputs
  common::Result<std::vector<std::shared_ptr<models::OutputDevice>>>
    get_all_outputs() const;

  // Enable/disable
  common::Result<void> enable_output(const common::UUID& output_id);
  common::Result<void> disable_output(const common::UUID& output_id);

  // Create output device
  common::Result<std::shared_ptr<models::OutputDevice>> create_output(
    const std::string& name,
    models::OutputType type,
    models::OutputState safe_state = models::OutputState::OFF);

private:
  std::shared_ptr<repositories::IOutputRepository> output_repo_;
  std::shared_ptr<business::OutputManager> output_manager_;
};

} // namespace services
