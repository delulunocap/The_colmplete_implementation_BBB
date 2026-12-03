#include "sensor_controller.hpp"
#include "../common/logger.hpp"

namespace api {

SensorController::SensorController(
    std::shared_ptr<repositories::SensorRepository> sensor_repo,
    std::shared_ptr<repositories::ReadingRepository> reading_repo)
    : sensor_repo_(sensor_repo), reading_repo_(reading_repo) {
  common::Logger::debug("SensorController initialized");
}

ApiResponse<SensorController::GetSensorsResponse> SensorController::get_sensors(
    int page, int page_size) {
  try {
    auto result = sensor_repo_->read_all();
    if (!result.is_ok()) {
      return ApiResponse<GetSensorsResponse>::error_response(
          500, "Failed to retrieve sensors: " + result.error().message());
    }

    auto sensors = result.value();
    int total = sensors.size();
    int total_pages = (total + page_size - 1) / page_size;

    if (page < 1 || page > total_pages) {
      return ApiResponse<GetSensorsResponse>::error_response(
          400, "Invalid page number");
    }

    int start = (page - 1) * page_size;
    int end = std::min(start + page_size, (int)sensors.size());

    std::vector<std::shared_ptr<models::Sensor>> paged_sensors(
        sensors.begin() + start, sensors.begin() + end);

    GetSensorsResponse response{
        paged_sensors,
        {total, page, page_size, total_pages}
    };

    common::Logger::info("Retrieved %d sensors (page %d/%d)", 
                         paged_sensors.size(), page, total_pages);

    return ApiResponse<GetSensorsResponse>::success_response(response);
  } catch (const std::exception& e) {
    common::Logger::error("get_sensors exception: %s", e.what());
    return ApiResponse<GetSensorsResponse>::error_response(
        500, "Internal server error");
  }
}

ApiResponse<std::shared_ptr<models::Sensor>> SensorController::get_sensor(
    const std::string& sensor_id) {
  try {
    auto result = sensor_repo_->read(common::UUID(sensor_id));
    if (!result.is_ok()) {
      return ApiResponse<std::shared_ptr<models::Sensor>>::error_response(
          404, "Sensor not found");
    }

    common::Logger::info("Retrieved sensor: %s", sensor_id.c_str());
    return ApiResponse<std::shared_ptr<models::Sensor>>::success_response(
        result.value());
  } catch (const std::exception& e) {
    common::Logger::error("get_sensor exception: %s", e.what());
    return ApiResponse<std::shared_ptr<models::Sensor>>::error_response(
        500, "Internal server error");
  }
}

ApiResponse<std::shared_ptr<models::Sensor>> SensorController::create_sensor(
    const std::shared_ptr<models::Sensor>& sensor) {
  if (!sensor) {
    return ApiResponse<std::shared_ptr<models::Sensor>>::error_response(
        400, "Sensor object required");
  }

  auto validate_result = validate_sensor(sensor);
  if (!validate_result.is_ok()) {
    return ApiResponse<std::shared_ptr<models::Sensor>>::error_response(
        400, validate_result.error().message());
  }

  try {
    auto result = sensor_repo_->create(sensor);
    if (!result.is_ok()) {
      return ApiResponse<std::shared_ptr<models::Sensor>>::error_response(
          500, "Failed to create sensor");
    }

    common::Logger::info("Created sensor: %s", sensor->id().to_string().c_str());
    return ApiResponse<std::shared_ptr<models::Sensor>>::success_response(
        result.value());
  } catch (const std::exception& e) {
    common::Logger::error("create_sensor exception: %s", e.what());
    return ApiResponse<std::shared_ptr<models::Sensor>>::error_response(
        500, "Internal server error");
  }
}

ApiResponse<std::shared_ptr<models::Sensor>> SensorController::update_sensor(
    const std::string& sensor_id,
    const std::shared_ptr<models::Sensor>& sensor) {
  if (!sensor) {
    return ApiResponse<std::shared_ptr<models::Sensor>>::error_response(
        400, "Sensor object required");
  }

  auto validate_result = validate_sensor(sensor);
  if (!validate_result.is_ok()) {
    return ApiResponse<std::shared_ptr<models::Sensor>>::error_response(
        400, validate_result.error().message());
  }

  try {
    auto result = sensor_repo_->update(sensor);
    if (!result.is_ok()) {
      return ApiResponse<std::shared_ptr<models::Sensor>>::error_response(
          500, "Failed to update sensor");
    }

    common::Logger::info("Updated sensor: %s", sensor_id.c_str());
    return ApiResponse<std::shared_ptr<models::Sensor>>::success_response(
        sensor);
  } catch (const std::exception& e) {
    common::Logger::error("update_sensor exception: %s", e.what());
    return ApiResponse<std::shared_ptr<models::Sensor>>::error_response(
        500, "Internal server error");
  }
}

ApiResponse<void> SensorController::delete_sensor(const std::string& sensor_id) {
  try {
    auto result = sensor_repo_->delete_sensor(common::UUID(sensor_id));
    if (!result.is_ok()) {
      return ApiResponse<void>::error_response(
          404, "Sensor not found");
    }

    common::Logger::info("Deleted sensor: %s", sensor_id.c_str());
    return ApiResponse<void>::success_response();
  } catch (const std::exception& e) {
    common::Logger::error("delete_sensor exception: %s", e.what());
    return ApiResponse<void>::error_response(500, "Internal server error");
  }
}

ApiResponse<SensorController::GetReadingsResponse>
SensorController::get_readings(const std::string& sensor_id, int page,
                                int page_size) {
  try {
    auto result = reading_repo_->read_by_sensor(common::UUID(sensor_id), 1000);
    if (!result.is_ok()) {
      return ApiResponse<GetReadingsResponse>::error_response(
          500, "Failed to retrieve readings");
    }

    auto readings = result.value();
    int total = readings.size();
    int total_pages = (total + page_size - 1) / page_size;

    if (page < 1 || page > total_pages) {
      return ApiResponse<GetReadingsResponse>::error_response(
          400, "Invalid page number");
    }

    int start = (page - 1) * page_size;
    int end = std::min(start + page_size, (int)readings.size());

    std::vector<std::shared_ptr<models::SensorReading>> paged_readings(
        readings.begin() + start, readings.begin() + end);

    GetReadingsResponse response{
        paged_readings,
        {total, page, page_size, total_pages}
    };

    common::Logger::info("Retrieved %d readings for sensor %s (page %d/%d)",
                         paged_readings.size(), sensor_id.c_str(), page, total_pages);

    return ApiResponse<GetReadingsResponse>::success_response(response);
  } catch (const std::exception& e) {
    common::Logger::error("get_readings exception: %s", e.what());
    return ApiResponse<GetReadingsResponse>::error_response(
        500, "Internal server error");
  }
}

ApiResponse<SensorController::GetReadingsResponse>
SensorController::get_readings_csv(const std::string& sensor_id,
                                    const std::string& from_time,
                                    const std::string& to_time) {
  try {
    auto result = reading_repo_->read_by_sensor(common::UUID(sensor_id), 10000);
    if (!result.is_ok()) {
      return ApiResponse<GetReadingsResponse>::error_response(
          500, "Failed to retrieve readings");
    }

    auto readings = result.value();
    GetReadingsResponse response{
        readings,
        {(int)readings.size(), 1, (int)readings.size(), 1}
    };

    common::Logger::info("Retrieved %zu readings for CSV export (sensor: %s)",
                         readings.size(), sensor_id.c_str());

    return ApiResponse<GetReadingsResponse>::success_response(response);
  } catch (const std::exception& e) {
    common::Logger::error("get_readings_csv exception: %s", e.what());
    return ApiResponse<GetReadingsResponse>::error_response(
        500, "Internal server error");
  }
}

common::Result<void> SensorController::validate_sensor(
    const std::shared_ptr<models::Sensor>& sensor) {
  if (!sensor) {
    return common::Error(common::ErrorCode::INVALID_ARGUMENT,
                         "Sensor cannot be null");
  }

  // TODO: Add validation for sensor fields
  // - name: 1-255 characters
  // - type: valid SensorType enum
  // - unit: 1-50 characters
  // - polling_interval_ms: >= 100
  // - connection_interface: valid enum

  return common::Result<void>();
}

}  // namespace api
