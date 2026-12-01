#pragma once

#include "../common/uuid.hpp"
#include "../models/output_device.hpp"
#include "../services/control_service.hpp"
#include "response.hpp"
#include <memory>
#include <string>

namespace api {

class OutputController {
public:
  explicit OutputController(std::shared_ptr<services::ControlService> control_service);

  // GET /api/v1/outputs - List all outputs
  ApiResponse<std::string> get_outputs() const;

  // GET /api/v1/outputs/{id} - Get single output
  ApiResponse<std::string> get_output(const std::string& output_id) const;

  // PUT /api/v1/outputs/{id}/state - Set output state (payload: {"state": "on|off"})
  ApiResponse<std::string> set_output_state(
    const std::string& output_id,
    const std::string& state) const;

  // POST /api/v1/outputs/{id}/on - Turn on
  ApiResponse<std::string> turn_on(const std::string& output_id) const;

  // POST /api/v1/outputs/{id}/off - Turn off
  ApiResponse<std::string> turn_off(const std::string& output_id) const;

  // POST /api/v1/outputs/{id}/toggle - Toggle state
  ApiResponse<std::string> toggle(const std::string& output_id) const;

  // POST /api/v1/outputs/{id}/enable - Enable output
  ApiResponse<void> enable_output(const std::string& output_id) const;

  // POST /api/v1/outputs/{id}/disable - Disable output
  ApiResponse<void> disable_output(const std::string& output_id) const;

private:
  std::shared_ptr<services::ControlService> control_service_;

  static std::string output_to_json_string(
    const std::shared_ptr<models::OutputDevice>& output);

  static std::string state_to_string(models::OutputState state);
};

} // namespace api
