#include "diagnostics_controller.hpp"
#include <sstream>
#include <iomanip>

namespace api {

DiagnosticsController::DiagnosticsController(
    std::shared_ptr<services::DiagnosticsService> diagnostics_service)
    : diagnostics_service_(diagnostics_service) {}

ApiResponse<std::string> DiagnosticsController::get_diagnostics() const {
  if (!diagnostics_service_) {
    return ApiResponse<std::string>::error_response(500, "Service not initialized");
  }

  auto result = diagnostics_service_->get_metrics();
  if (!result.is_ok()) {
    return ApiResponse<std::string>::error_response(500, result.error().message());
  }

  const auto& metrics = *result;
  std::stringstream ss;
  ss << std::fixed << std::setprecision(2);
  ss << "{"
     << "\"cpu_percent\":" << metrics.cpu_percent << ","
     << "\"memory_mb\":" << metrics.memory_mb << ","
     << "\"disk_percent\":" << metrics.disk_percent << ","
     << "\"uptime_seconds\":" << metrics.uptime_seconds << ","
     << "\"system_state\":\"" << metrics.system_state << "\","
     << "\"event_queue_depth\":" << metrics.event_queue_depth << ","
     << "\"event_queue_max\":" << metrics.event_queue_max << ","
     << "\"event_queue_dropped\":" << metrics.event_queue_dropped
     << "}";

  return ApiResponse<std::string>::ok(ss.str());
}

ApiResponse<std::string> DiagnosticsController::get_health() const {
  if (!diagnostics_service_) {
    return ApiResponse<std::string>::error_response(500, "Service not initialized");
  }

  auto health = diagnostics_service_->is_healthy();

  std::stringstream ss;
  ss << "{ \"healthy\": " << (health.is_ok() ? "true" : "false");

  if (!health.is_ok()) {
    ss << ", \"reason\": \"" << health.error().message() << "\"";
  }
  ss << " }";

  return ApiResponse<std::string>::ok(ss.str());
}

ApiResponse<std::string> DiagnosticsController::get_cpu() const {
  if (!diagnostics_service_) {
    return ApiResponse<std::string>::error_response(500, "Service not initialized");
  }

  auto result = diagnostics_service_->get_metrics();
  if (!result.is_ok()) {
    return ApiResponse<std::string>::error_response(500, result.error().message());
  }

  std::stringstream ss;
  ss << std::fixed << std::setprecision(2);
  ss << "{ \"cpu_percent\": " << result.value().cpu_percent << " }";

  return ApiResponse<std::string>::ok(ss.str());
}

ApiResponse<std::string> DiagnosticsController::get_memory() const {
  if (!diagnostics_service_) {
    return ApiResponse<std::string>::error_response(500, "Service not initialized");
  }

  auto result = diagnostics_service_->get_metrics();
  if (!result.is_ok()) {
    return ApiResponse<std::string>::error_response(500, result.error().message());
  }

  std::stringstream ss;
  ss << "{ \"memory_mb\": " << result.value().memory_mb << " }";

  return ApiResponse<std::string>::ok(ss.str());
}

ApiResponse<std::string> DiagnosticsController::get_disk() const {
  if (!diagnostics_service_) {
    return ApiResponse<std::string>::error_response(500, "Service not initialized");
  }

  auto result = diagnostics_service_->get_metrics();
  if (!result.is_ok()) {
    return ApiResponse<std::string>::error_response(500, result.error().message());
  }

  std::stringstream ss;
  ss << std::fixed << std::setprecision(2);
  ss << "{ \"disk_percent\": " << result.value().disk_percent << " }";

  return ApiResponse<std::string>::ok(ss.str());
}

ApiResponse<std::string> DiagnosticsController::get_uptime() const {
  if (!diagnostics_service_) {
    return ApiResponse<std::string>::error_response(500, "Service not initialized");
  }

  auto result = diagnostics_service_->get_uptime_seconds();
  if (!result.is_ok()) {
    return ApiResponse<std::string>::error_response(500, result.error().message());
  }

  std::stringstream ss;
  ss << "{ \"uptime_seconds\": " << *result << " }";

  return ApiResponse<std::string>::ok(ss.str());
}

ApiResponse<std::string> DiagnosticsController::get_state() const {
  if (!diagnostics_service_) {
    return ApiResponse<std::string>::error_response(500, "Service not initialized");
  }

  auto result = diagnostics_service_->get_system_state();
  if (!result.is_ok()) {
    return ApiResponse<std::string>::error_response(500, result.error().message());
  }

  std::stringstream ss;
  ss << "{ \"state\": \"" << *result << "\" }";

  return ApiResponse<std::string>::ok(ss.str());
}

} // namespace api
