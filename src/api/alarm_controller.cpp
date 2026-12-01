#include "alarm_controller.hpp"
#include <sstream>

namespace api {

AlarmController::AlarmController(
    std::shared_ptr<services::AlarmService> alarm_service)
    : alarm_service_(alarm_service) {}

ApiResponse<std::string> AlarmController::get_active_alarms() const {
  if (!alarm_service_) {
    return ApiResponse<std::string>::error_response(500, "Service not initialized");
  }

  auto result = alarm_service_->get_active_alarms();
  if (!result.is_ok()) {
    return ApiResponse<std::string>::error_response(500, result.error().message());
  }

  std::string response = "[";
  bool first = true;
  for (const auto& alarm : *result) {
    if (!first) response += ",";
    response += alarm_to_json_string(alarm);
    first = false;
  }
  response += "]";

  return ApiResponse<std::string>::ok(response);
}

ApiResponse<std::string> AlarmController::get_critical_alarms() const {
  if (!alarm_service_) {
    return ApiResponse<std::string>::error_response(500, "Service not initialized");
  }

  auto result = alarm_service_->get_critical_alarms();
  if (!result.is_ok()) {
    return ApiResponse<std::string>::error_response(500, result.error().message());
  }

  std::string response = "[";
  bool first = true;
  for (const auto& alarm : *result) {
    if (!first) response += ",";
    response += alarm_to_json_string(alarm);
    first = false;
  }
  response += "]";

  return ApiResponse<std::string>::ok(response);
}

ApiResponse<std::string> AlarmController::get_alarm(const std::string& alarm_id) const {
  // Placeholder - requires full Alarm retrieval implementation
  return ApiResponse<std::string>::error_response(501, "Not implemented");
}

ApiResponse<void> AlarmController::acknowledge_alarm(
    const std::string& alarm_id,
    const std::string& by) const {

  if (!alarm_service_) {
    return ApiResponse<void>::error_response(500, "Service not initialized");
  }

  common::UUID id;
  try {
    id = common::UUID(alarm_id);
  } catch (...) {
    return ApiResponse<void>::error_response(400, "Invalid alarm ID format");
  }

  auto result = alarm_service_->acknowledge_alarm(id, by);
  if (!result.is_ok()) {
    return ApiResponse<void>::error_response(500, result.error().message());
  }

  return ApiResponse<void>::ok();
}

ApiResponse<void> AlarmController::clear_alarm(const std::string& alarm_id) const {
  if (!alarm_service_) {
    return ApiResponse<void>::error_response(500, "Service not initialized");
  }

  common::UUID id;
  try {
    id = common::UUID(alarm_id);
  } catch (...) {
    return ApiResponse<void>::error_response(400, "Invalid alarm ID format");
  }

  auto result = alarm_service_->clear_alarm(id);
  if (!result.is_ok()) {
    return ApiResponse<void>::error_response(500, result.error().message());
  }

  return ApiResponse<void>::ok();
}

ApiResponse<std::string> AlarmController::get_alarm_count() const {
  if (!alarm_service_) {
    return ApiResponse<std::string>::error_response(500, "Service not initialized");
  }

  auto result = alarm_service_->get_active_alarm_count();
  if (!result.is_ok()) {
    return ApiResponse<std::string>::error_response(500, result.error().message());
  }

  std::stringstream ss;
  ss << "{ \"count\": " << *result << " }";
  return ApiResponse<std::string>::ok(ss.str());
}

std::string AlarmController::alarm_to_json_string(
    const std::shared_ptr<models::Alarm>& alarm) {

  std::string severity_str = "info";
  switch (alarm->severity()) {
    case models::AlarmSeverity::CRITICAL: severity_str = "critical"; break;
    case models::AlarmSeverity::WARNING: severity_str = "warning"; break;
    case models::AlarmSeverity::INFO: severity_str = "info"; break;
  }

  std::string state_str = "active";
  switch (alarm->state()) {
    case models::AlarmState::ACKNOWLEDGED: state_str = "acknowledged"; break;
    case models::AlarmState::CLEARED: state_str = "cleared"; break;
    default: state_str = "active";
  }

  std::stringstream ss;
  ss << "{"
     << "\"id\":\"" << alarm->id().to_string() << "\","
     << "\"severity\":\"" << severity_str << "\","
     << "\"state\":\"" << state_str << "\","
     << "\"message\":\"" << alarm->message() << "\","
     << "\"raised_at\":" << alarm->raised_at().time_since_epoch().count()
     << "}";
  return ss.str();
}

} // namespace api
