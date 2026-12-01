#include "sensor_controller.hpp"
#include <sstream>

namespace api {

SensorController::SensorController(
    std::shared_ptr<services::MonitoringService> monitoring_service)
    : monitoring_service_(monitoring_service) {}

ApiResponse<std::string>
SensorController::get_sensors(int page, int per_page) const {
  if (!monitoring_service_) {
    return ApiResponse<std::string>::error_response(500, "Service not initialized");
  }

  auto result = monitoring_service_->get_all_sensors();
  if (!result.is_ok()) {
    return ApiResponse<std::string>::error_response(500, result.error().message());
  }

  std::string response = "[";
  bool first = true;
  for (const auto& sensor : *result) {
    if (!first) response += ",";
    response += sensor_to_json_string(sensor);
    first = false;
  }
  response += "]";

  return ApiResponse<std::string>::ok(response);
}

ApiResponse<std::string>
SensorController::get_sensor(const std::string& sensor_id) const {
  if (!monitoring_service_) {
    return ApiResponse<std::string>::error_response(500, "Service not initialized");
  }

  common::UUID id;
  try {
    id = common::UUID(sensor_id);
  } catch (...) {
    return ApiResponse<std::string>::error_response(400, "Invalid sensor ID format");
  }

  auto result = monitoring_service_->get_sensor(id);
  if (!result.is_ok()) {
    if (result.error().code() == common::ErrorCode::SENSOR_NOT_FOUND) {
      return ApiResponse<std::string>::error_response(404, "Sensor not found");
    }
    return ApiResponse<std::string>::error_response(500, result.error().message());
  }

  return ApiResponse<std::string>::ok(sensor_to_json_string(*result));
}

ApiResponse<std::string>
SensorController::create_sensor(const std::string& payload) const {
  // TODO: Parse JSON payload (requires nlohmann_json or custom parser)
  return ApiResponse<std::string>::error_response(501, "Not implemented");
}

ApiResponse<std::string>
SensorController::update_sensor(
    const std::string& sensor_id,
    const std::string& payload) const {
  return ApiResponse<std::string>::error_response(501, "Not implemented");
}

ApiResponse<void>
SensorController::delete_sensor(const std::string& sensor_id) const {
  return ApiResponse<void>::error_response(501, "Not implemented");
}

ApiResponse<void>
SensorController::enable_sensor(const std::string& sensor_id) const {
  if (!monitoring_service_) {
    return ApiResponse<void>::error_response(500, "Service not initialized");
  }

  common::UUID id;
  try {
    id = common::UUID(sensor_id);
  } catch (...) {
    return ApiResponse<void>::error_response(400, "Invalid sensor ID format");
  }

  auto result = monitoring_service_->enable_sensor(id);
  if (!result.is_ok()) {
    return ApiResponse<void>::error_response(500, result.error().message());
  }

  return ApiResponse<void>::ok();
}

ApiResponse<void>
SensorController::disable_sensor(const std::string& sensor_id) const {
  if (!monitoring_service_) {
    return ApiResponse<void>::error_response(500, "Service not initialized");
  }

  common::UUID id;
  try {
    id = common::UUID(sensor_id);
  } catch (...) {
    return ApiResponse<void>::error_response(400, "Invalid sensor ID format");
  }

  auto result = monitoring_service_->disable_sensor(id);
  if (!result.is_ok()) {
    return ApiResponse<void>::error_response(500, result.error().message());
  }

  return ApiResponse<void>::ok();
}

std::string
SensorController::sensor_to_json_string(const std::shared_ptr<models::Sensor>& sensor) {
  std::string status_str = "unknown";
  switch (sensor->status()) {
    case models::SensorStatus::ONLINE: status_str = "online"; break;
    case models::SensorStatus::OFFLINE: status_str = "offline"; break;
    case models::SensorStatus::ERROR: status_str = "error"; break;
    case models::SensorStatus::DISABLED: status_str = "disabled"; break;
    default: status_str = "unknown";
  }

  std::stringstream ss;
  ss << "{"
     << "\"id\":\"" << sensor->id().to_string() << "\","
     << "\"name\":\"" << sensor->name() << "\","
     << "\"unit\":\"" << sensor->unit() << "\","
     << "\"status\":\"" << status_str << "\","
     << "\"enabled\":" << (sensor->enabled() ? "true" : "false") << ","
     << "\"polling_interval_ms\":" << sensor->polling_interval_ms()
     << "}";
  return ss.str();
}

} // namespace api
