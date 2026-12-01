#include "readings_controller.hpp"
#include <sstream>
#include <ctime>
#include <iomanip>

namespace api {

ReadingsController::ReadingsController(
    std::shared_ptr<services::HistoryService> history_service)
    : history_service_(history_service) {}

ApiResponse<std::string> ReadingsController::get_readings(
    const std::string& sensor_id,
    const std::string& from_param,
    const std::string& to_param,
    const std::string& format,
    int limit) const {

  if (!history_service_) {
    return ApiResponse<std::string>::error_response(500, "Service not initialized");
  }

  common::UUID id;
  try {
    id = common::UUID(sensor_id);
  } catch (...) {
    return ApiResponse<std::string>::error_response(400, "Invalid sensor ID format");
  }

  try {
    auto from = parse_timestamp(from_param);
    auto to = parse_timestamp(to_param);

    auto result = history_service_->get_readings(id, from, to, limit);
    if (!result.is_ok()) {
      return ApiResponse<std::string>::error_response(500, result.error().message());
    }

    std::string response;
    if (format == "csv") {
      response = readings_to_csv(*result);
    } else {
      response = readings_to_json(*result);
    }

    return ApiResponse<std::string>::ok(response);
  } catch (const std::exception& e) {
    return ApiResponse<std::string>::error_response(400, std::string("Invalid timestamp: ") + e.what());
  }
}

ApiResponse<std::string> ReadingsController::get_readings_1h(
    const std::string& sensor_id) const {

  if (!history_service_) {
    return ApiResponse<std::string>::error_response(500, "Service not initialized");
  }

  common::UUID id;
  try {
    id = common::UUID(sensor_id);
  } catch (...) {
    return ApiResponse<std::string>::error_response(400, "Invalid sensor ID format");
  }

  auto result = history_service_->get_readings_last_hour(id);
  if (!result.is_ok()) {
    return ApiResponse<std::string>::error_response(500, result.error().message());
  }

  return ApiResponse<std::string>::ok(readings_to_json(*result));
}

ApiResponse<std::string> ReadingsController::get_readings_6h(
    const std::string& sensor_id) const {

  if (!history_service_) {
    return ApiResponse<std::string>::error_response(500, "Service not initialized");
  }

  common::UUID id;
  try {
    id = common::UUID(sensor_id);
  } catch (...) {
    return ApiResponse<std::string>::error_response(400, "Invalid sensor ID format");
  }

  auto result = history_service_->get_readings_last_6_hours(id);
  if (!result.is_ok()) {
    return ApiResponse<std::string>::error_response(500, result.error().message());
  }

  return ApiResponse<std::string>::ok(readings_to_json(*result));
}

ApiResponse<std::string> ReadingsController::get_readings_24h(
    const std::string& sensor_id) const {

  if (!history_service_) {
    return ApiResponse<std::string>::error_response(500, "Service not initialized");
  }

  common::UUID id;
  try {
    id = common::UUID(sensor_id);
  } catch (...) {
    return ApiResponse<std::string>::error_response(400, "Invalid sensor ID format");
  }

  auto result = history_service_->get_readings_last_24_hours(id);
  if (!result.is_ok()) {
    return ApiResponse<std::string>::error_response(500, result.error().message());
  }

  return ApiResponse<std::string>::ok(readings_to_json(*result));
}

ApiResponse<std::string> ReadingsController::get_readings_7d(
    const std::string& sensor_id) const {

  if (!history_service_) {
    return ApiResponse<std::string>::error_response(500, "Service not initialized");
  }

  common::UUID id;
  try {
    id = common::UUID(sensor_id);
  } catch (...) {
    return ApiResponse<std::string>::error_response(400, "Invalid sensor ID format");
  }

  auto result = history_service_->get_readings_last_7_days(id);
  if (!result.is_ok()) {
    return ApiResponse<std::string>::error_response(500, result.error().message());
  }

  return ApiResponse<std::string>::ok(readings_to_json(*result));
}

ApiResponse<std::string> ReadingsController::get_readings_30d(
    const std::string& sensor_id) const {

  if (!history_service_) {
    return ApiResponse<std::string>::error_response(500, "Service not initialized");
  }

  common::UUID id;
  try {
    id = common::UUID(sensor_id);
  } catch (...) {
    return ApiResponse<std::string>::error_response(400, "Invalid sensor ID format");
  }

  auto result = history_service_->get_readings_last_30_days(id);
  if (!result.is_ok()) {
    return ApiResponse<std::string>::error_response(500, result.error().message());
  }

  return ApiResponse<std::string>::ok(readings_to_json(*result));
}

ApiResponse<std::string> ReadingsController::get_statistics(
    const std::string& sensor_id,
    const std::string& from_param,
    const std::string& to_param) const {

  if (!history_service_) {
    return ApiResponse<std::string>::error_response(500, "Service not initialized");
  }

  common::UUID id;
  try {
    id = common::UUID(sensor_id);
  } catch (...) {
    return ApiResponse<std::string>::error_response(400, "Invalid sensor ID format");
  }

  try {
    auto from = parse_timestamp(from_param);
    auto to = parse_timestamp(to_param);

    auto result = history_service_->get_reading_statistics(id, from, to);
    if (!result.is_ok()) {
      return ApiResponse<std::string>::error_response(500, result.error().message());
    }

    std::stringstream ss;
    const auto& stats = *result;
    ss << "{"
       << "\"min\":" << stats.min_value << ","
       << "\"max\":" << stats.max_value << ","
       << "\"avg\":" << stats.avg_value << ","
       << "\"count\":" << stats.count
       << "}";

    return ApiResponse<std::string>::ok(ss.str());
  } catch (const std::exception& e) {
    return ApiResponse<std::string>::error_response(400, std::string("Invalid timestamp: ") + e.what());
  }
}

std::string ReadingsController::readings_to_json(
    const std::vector<std::shared_ptr<models::SensorReading>>& readings) {

  std::string response = "[";
  bool first = true;
  for (const auto& reading : readings) {
    if (!first) response += ",";

    std::stringstream ss;
    ss << "{"
       << "\"id\":\"" << reading->id().to_string() << "\","
       << "\"value\":" << reading->value() << ","
       << "\"timestamp\":" << reading->timestamp().time_since_epoch().count() << ","
       << "\"quality\":\"good\""
       << "}";
    response += ss.str();
    first = false;
  }
  response += "]";
  return response;
}

std::string ReadingsController::readings_to_csv(
    const std::vector<std::shared_ptr<models::SensorReading>>& readings) {

  std::stringstream ss;
  ss << "timestamp,value,quality\n";

  for (const auto& reading : readings) {
    ss << reading->timestamp().time_since_epoch().count() << ","
       << reading->value() << ","
       << "good\n";
  }

  return ss.str();
}

std::chrono::system_clock::time_point ReadingsController::parse_timestamp(
    const std::string& timestamp_str) {

  // Parse unix timestamp (seconds since epoch)
  auto seconds = std::stoll(timestamp_str);
  return std::chrono::system_clock::time_point(
    std::chrono::seconds(seconds));
}

} // namespace api
