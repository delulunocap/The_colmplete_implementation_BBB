#include "configuration_controller.hpp"
#include <sstream>
#include <iomanip>

namespace api {

ConfigurationController::ConfigurationController(
    std::shared_ptr<services::ConfigurationService> config_service)
    : config_service_(config_service) {}

ApiResponse<std::string> ConfigurationController::get_all_settings() const {
  if (!config_service_) {
    return ApiResponse<std::string>::error_response(500, "Service not initialized");
  }

  auto result = config_service_->get_all_settings();
  if (!result.is_ok()) {
    return ApiResponse<std::string>::error_response(500, result.error().message());
  }

  std::string response = "[";
  bool first = true;
  for (const auto& setting : *result) {
    if (!first) response += ",";

    std::stringstream ss;
    ss << "{"
       << "\"key\":\"" << setting.key << "\","
       << "\"value\":\"" << setting.value << "\","
       << "\"type\":\"" << setting.type << "\","
       << "\"category\":\"" << setting.category << "\","
       << "\"requires_restart\":" << (setting.requires_restart ? "true" : "false") << ","
       << "\"description\":\"" << setting.description << "\""
       << "}";
    response += ss.str();
    first = false;
  }
  response += "]";

  return ApiResponse<std::string>::ok(response);
}

ApiResponse<std::string> ConfigurationController::get_setting(const std::string& key) const {
  if (!config_service_) {
    return ApiResponse<std::string>::error_response(500, "Service not initialized");
  }

  auto result = config_service_->get_setting(key);
  if (!result.is_ok()) {
    return ApiResponse<std::string>::error_response(400, result.error().message());
  }

  const auto& setting = *result;
  std::stringstream ss;
  ss << "{"
     << "\"key\":\"" << setting.key << "\","
     << "\"value\":\"" << setting.value << "\","
     << "\"type\":\"" << setting.type << "\","
     << "\"category\":\"" << setting.category << "\","
     << "\"requires_restart\":" << (setting.requires_restart ? "true" : "false") << ","
     << "\"description\":\"" << setting.description << "\""
     << "}";

  return ApiResponse<std::string>::ok(ss.str());
}

ApiResponse<std::string> ConfigurationController::update_setting(
    const std::string& key, const std::string& value) const {

  if (!config_service_) {
    return ApiResponse<std::string>::error_response(500, "Service not initialized");
  }

  auto result = config_service_->update_setting(key, value);
  if (!result.is_ok()) {
    return ApiResponse<std::string>::error_response(400, result.error().message());
  }

  std::stringstream ss;
  ss << "{\"status\":\"ok\",\"key\":\"" << key << "\",\"value\":\"" << value << "\"}";
  return ApiResponse<std::string>::ok(ss.str());
}

ApiResponse<std::string> ConfigurationController::create_sensor(
    const std::string& name, const std::string& type,
    const std::string& unit, int polling_interval_ms) const {

  if (!config_service_) {
    return ApiResponse<std::string>::error_response(500, "Service not initialized");
  }

  auto result = config_service_->create_sensor(name, type, unit, polling_interval_ms);
  if (!result.is_ok()) {
    return ApiResponse<std::string>::error_response(400, result.error().message());
  }

  const auto& sensor = *result;
  std::stringstream ss;
  ss << "{"
     << "\"id\":\"" << sensor->id().to_string() << "\","
     << "\"name\":\"" << name << "\","
     << "\"type\":\"" << type << "\","
     << "\"unit\":\"" << unit << "\""
     << "}";

  return ApiResponse<std::string>::ok(ss.str());
}

ApiResponse<std::string> ConfigurationController::update_sensor(
    const std::string& id, const std::string& name) const {

  if (!config_service_) {
    return ApiResponse<std::string>::error_response(500, "Service not initialized");
  }

  common::UUID sensor_id;
  try {
    sensor_id = common::UUID(id);
  } catch (...) {
    return ApiResponse<std::string>::error_response(400, "Invalid sensor ID format");
  }

  auto result = config_service_->update_sensor(sensor_id, name);
  if (!result.is_ok()) {
    return ApiResponse<std::string>::error_response(400, result.error().message());
  }

  std::stringstream ss;
  ss << "{\"status\":\"ok\",\"id\":\"" << id << "\",\"name\":\"" << name << "\"}";
  return ApiResponse<std::string>::ok(ss.str());
}

ApiResponse<std::string> ConfigurationController::delete_sensor(const std::string& id) const {
  if (!config_service_) {
    return ApiResponse<std::string>::error_response(500, "Service not initialized");
  }

  common::UUID sensor_id;
  try {
    sensor_id = common::UUID(id);
  } catch (...) {
    return ApiResponse<std::string>::error_response(400, "Invalid sensor ID format");
  }

  auto result = config_service_->delete_sensor(sensor_id);
  if (!result.is_ok()) {
    return ApiResponse<std::string>::error_response(400, result.error().message());
  }

  std::stringstream ss;
  ss << "{\"status\":\"ok\",\"id\":\"" << id << "\"}";
  return ApiResponse<std::string>::ok(ss.str());
}

ApiResponse<std::string> ConfigurationController::create_output(
    const std::string& name, const std::string& type,
    const std::string& safe_state) const {

  if (!config_service_) {
    return ApiResponse<std::string>::error_response(500, "Service not initialized");
  }

  auto result = config_service_->create_output(name, type, safe_state);
  if (!result.is_ok()) {
    return ApiResponse<std::string>::error_response(400, result.error().message());
  }

  const auto& output = *result;
  std::stringstream ss;
  ss << "{"
     << "\"id\":\"" << output->id().to_string() << "\","
     << "\"name\":\"" << name << "\","
     << "\"type\":\"" << type << "\","
     << "\"safe_state\":\"" << safe_state << "\""
     << "}";

  return ApiResponse<std::string>::ok(ss.str());
}

ApiResponse<std::string> ConfigurationController::update_output(
    const std::string& id, const std::string& name) const {

  if (!config_service_) {
    return ApiResponse<std::string>::error_response(500, "Service not initialized");
  }

  common::UUID output_id;
  try {
    output_id = common::UUID(id);
  } catch (...) {
    return ApiResponse<std::string>::error_response(400, "Invalid output ID format");
  }

  auto result = config_service_->update_output(output_id, name);
  if (!result.is_ok()) {
    return ApiResponse<std::string>::error_response(400, result.error().message());
  }

  std::stringstream ss;
  ss << "{\"status\":\"ok\",\"id\":\"" << id << "\",\"name\":\"" << name << "\"}";
  return ApiResponse<std::string>::ok(ss.str());
}

ApiResponse<std::string> ConfigurationController::delete_output(const std::string& id) const {
  if (!config_service_) {
    return ApiResponse<std::string>::error_response(500, "Service not initialized");
  }

  common::UUID output_id;
  try {
    output_id = common::UUID(id);
  } catch (...) {
    return ApiResponse<std::string>::error_response(400, "Invalid output ID format");
  }

  auto result = config_service_->delete_output(output_id);
  if (!result.is_ok()) {
    return ApiResponse<std::string>::error_response(400, result.error().message());
  }

  std::stringstream ss;
  ss << "{\"status\":\"ok\",\"id\":\"" << id << "\"}";
  return ApiResponse<std::string>::ok(ss.str());
}

ApiResponse<std::string> ConfigurationController::create_rule(
    const std::string& sensor_id, const std::string& op,
    double threshold, const std::string& output_id,
    const std::string& action, int priority) const {

  if (!config_service_) {
    return ApiResponse<std::string>::error_response(500, "Service not initialized");
  }

  common::UUID s_id, o_id;
  try {
    s_id = common::UUID(sensor_id);
    o_id = common::UUID(output_id);
  } catch (...) {
    return ApiResponse<std::string>::error_response(400, "Invalid ID format");
  }

  auto result = config_service_->create_rule(s_id, op, threshold, o_id, action, priority);
  if (!result.is_ok()) {
    return ApiResponse<std::string>::error_response(400, result.error().message());
  }

  const auto& rule = *result;
  std::stringstream ss;
  ss << "{"
     << "\"id\":\"" << rule->id().to_string() << "\","
     << "\"sensor_id\":\"" << sensor_id << "\","
     << "\"operator\":\"" << op << "\","
     << "\"threshold\":" << threshold << ","
     << "\"output_id\":\"" << output_id << "\","
     << "\"action\":\"" << action << "\","
     << "\"priority\":" << priority
     << "}";

  return ApiResponse<std::string>::ok(ss.str());
}

ApiResponse<std::string> ConfigurationController::update_rule(
    const std::string& id, int priority) const {

  if (!config_service_) {
    return ApiResponse<std::string>::error_response(500, "Service not initialized");
  }

  common::UUID rule_id;
  try {
    rule_id = common::UUID(id);
  } catch (...) {
    return ApiResponse<std::string>::error_response(400, "Invalid rule ID format");
  }

  auto result = config_service_->update_rule(rule_id, priority);
  if (!result.is_ok()) {
    return ApiResponse<std::string>::error_response(400, result.error().message());
  }

  std::stringstream ss;
  ss << "{\"status\":\"ok\",\"id\":\"" << id << "\",\"priority\":" << priority << "}";
  return ApiResponse<std::string>::ok(ss.str());
}

ApiResponse<std::string> ConfigurationController::delete_rule(const std::string& id) const {
  if (!config_service_) {
    return ApiResponse<std::string>::error_response(500, "Service not initialized");
  }

  common::UUID rule_id;
  try {
    rule_id = common::UUID(id);
  } catch (...) {
    return ApiResponse<std::string>::error_response(400, "Invalid rule ID format");
  }

  auto result = config_service_->delete_rule(rule_id);
  if (!result.is_ok()) {
    return ApiResponse<std::string>::error_response(400, result.error().message());
  }

  std::stringstream ss;
  ss << "{\"status\":\"ok\",\"id\":\"" << id << "\"}";
  return ApiResponse<std::string>::ok(ss.str());
}

} // namespace api
