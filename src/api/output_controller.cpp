#include "output_controller.hpp"
#include <sstream>

namespace api {

OutputController::OutputController(
    std::shared_ptr<services::ControlService> control_service)
    : control_service_(control_service) {}

ApiResponse<std::string> OutputController::get_outputs() const {
  if (!control_service_) {
    return ApiResponse<std::string>::error_response(500, "Service not initialized");
  }

  auto result = control_service_->get_all_outputs();
  if (!result.is_ok()) {
    return ApiResponse<std::string>::error_response(500, result.error().message());
  }

  std::string response = "[";
  bool first = true;
  for (const auto& output : *result) {
    if (!first) response += ",";
    response += output_to_json_string(output);
    first = false;
  }
  response += "]";

  return ApiResponse<std::string>::ok(response);
}

ApiResponse<std::string> OutputController::get_output(
    const std::string& output_id) const {

  if (!control_service_) {
    return ApiResponse<std::string>::error_response(500, "Service not initialized");
  }

  common::UUID id;
  try {
    id = common::UUID(output_id);
  } catch (...) {
    return ApiResponse<std::string>::error_response(400, "Invalid output ID format");
  }

  // TODO: Get specific output from service
  return ApiResponse<std::string>::error_response(501, "Not implemented");
}

ApiResponse<std::string> OutputController::set_output_state(
    const std::string& output_id,
    const std::string& state) const {

  if (!control_service_) {
    return ApiResponse<std::string>::error_response(500, "Service not initialized");
  }

  common::UUID id;
  try {
    id = common::UUID(output_id);
  } catch (...) {
    return ApiResponse<std::string>::error_response(400, "Invalid output ID format");
  }

  // Parse state
  models::OutputState target_state = models::OutputState::OFF;
  if (state == "on") {
    target_state = models::OutputState::ON;
  } else if (state == "off") {
    target_state = models::OutputState::OFF;
  } else if (state == "toggle") {
    return toggle(output_id);
  } else {
    return ApiResponse<std::string>::error_response(400, "Invalid state: on|off|toggle");
  }

  // TODO: Set state via control service
  return ApiResponse<std::string>::error_response(501, "Not implemented");
}

ApiResponse<std::string> OutputController::turn_on(const std::string& output_id) const {
  if (!control_service_) {
    return ApiResponse<std::string>::error_response(500, "Service not initialized");
  }

  common::UUID id;
  try {
    id = common::UUID(output_id);
  } catch (...) {
    return ApiResponse<std::string>::error_response(400, "Invalid output ID format");
  }

  auto result = control_service_->turn_on(id);
  if (!result.is_ok()) {
    return ApiResponse<std::string>::error_response(500, result.error().message());
  }

  std::stringstream ss;
  ss << "{ \"state\": \"" << state_to_string(*result) << "\" }";
  return ApiResponse<std::string>::ok(ss.str());
}

ApiResponse<std::string> OutputController::turn_off(const std::string& output_id) const {
  if (!control_service_) {
    return ApiResponse<std::string>::error_response(500, "Service not initialized");
  }

  common::UUID id;
  try {
    id = common::UUID(output_id);
  } catch (...) {
    return ApiResponse<std::string>::error_response(400, "Invalid output ID format");
  }

  auto result = control_service_->turn_off(id);
  if (!result.is_ok()) {
    return ApiResponse<std::string>::error_response(500, result.error().message());
  }

  std::stringstream ss;
  ss << "{ \"state\": \"" << state_to_string(*result) << "\" }";
  return ApiResponse<std::string>::ok(ss.str());
}

ApiResponse<std::string> OutputController::toggle(const std::string& output_id) const {
  if (!control_service_) {
    return ApiResponse<std::string>::error_response(500, "Service not initialized");
  }

  common::UUID id;
  try {
    id = common::UUID(output_id);
  } catch (...) {
    return ApiResponse<std::string>::error_response(400, "Invalid output ID format");
  }

  auto result = control_service_->toggle(id);
  if (!result.is_ok()) {
    return ApiResponse<std::string>::error_response(500, result.error().message());
  }

  std::stringstream ss;
  ss << "{ \"state\": \"" << state_to_string(*result) << "\" }";
  return ApiResponse<std::string>::ok(ss.str());
}

ApiResponse<void> OutputController::enable_output(const std::string& output_id) const {
  if (!control_service_) {
    return ApiResponse<void>::error_response(500, "Service not initialized");
  }

  common::UUID id;
  try {
    id = common::UUID(output_id);
  } catch (...) {
    return ApiResponse<void>::error_response(400, "Invalid output ID format");
  }

  auto result = control_service_->enable_output(id);
  if (!result.is_ok()) {
    return ApiResponse<void>::error_response(500, result.error().message());
  }

  return ApiResponse<void>::ok();
}

ApiResponse<void> OutputController::disable_output(const std::string& output_id) const {
  if (!control_service_) {
    return ApiResponse<void>::error_response(500, "Service not initialized");
  }

  common::UUID id;
  try {
    id = common::UUID(output_id);
  } catch (...) {
    return ApiResponse<void>::error_response(400, "Invalid output ID format");
  }

  auto result = control_service_->disable_output(id);
  if (!result.is_ok()) {
    return ApiResponse<void>::error_response(500, result.error().message());
  }

  return ApiResponse<void>::ok();
}

std::string OutputController::output_to_json_string(
    const std::shared_ptr<models::OutputDevice>& output) {

  std::string type_str = "relay";
  std::string state_str = state_to_string(output->state());

  std::stringstream ss;
  ss << "{"
     << "\"id\":\"" << output->id().to_string() << "\","
     << "\"name\":\"" << output->name() << "\","
     << "\"type\":\"" << type_str << "\","
     << "\"state\":\"" << state_str << "\","
     << "\"enabled\":" << (output->enabled() ? "true" : "false")
     << "}";
  return ss.str();
}

std::string OutputController::state_to_string(models::OutputState state) {
  switch (state) {
    case models::OutputState::OFF: return "off";
    case models::OutputState::ON: return "on";
    case models::OutputState::FAULT: return "fault";
    case models::OutputState::DISABLED: return "disabled";
    default: return "unknown";
  }
}

} // namespace api
