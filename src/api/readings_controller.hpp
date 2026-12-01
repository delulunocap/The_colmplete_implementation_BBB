#pragma once

#include "../common/uuid.hpp"
#include "../models/sensor_reading.hpp"
#include "../services/history_service.hpp"
#include "response.hpp"
#include <memory>
#include <string>
#include <chrono>

namespace api {

class ReadingsController {
public:
  explicit ReadingsController(std::shared_ptr<services::HistoryService> history_service);

  // GET /api/v1/sensors/{id}/readings - Get readings with time range
  // Query params: from=timestamp&to=timestamp&format=json|csv&limit=100
  ApiResponse<std::string> get_readings(
    const std::string& sensor_id,
    const std::string& from_param,
    const std::string& to_param,
    const std::string& format = "json",
    int limit = 100) const;

  // Convenience endpoints for preset windows
  ApiResponse<std::string> get_readings_1h(const std::string& sensor_id) const;
  ApiResponse<std::string> get_readings_6h(const std::string& sensor_id) const;
  ApiResponse<std::string> get_readings_24h(const std::string& sensor_id) const;
  ApiResponse<std::string> get_readings_7d(const std::string& sensor_id) const;
  ApiResponse<std::string> get_readings_30d(const std::string& sensor_id) const;

  // Get statistics
  ApiResponse<std::string> get_statistics(
    const std::string& sensor_id,
    const std::string& from_param,
    const std::string& to_param) const;

private:
  std::shared_ptr<services::HistoryService> history_service_;

  static std::string readings_to_json(
    const std::vector<std::shared_ptr<models::SensorReading>>& readings);

  static std::string readings_to_csv(
    const std::vector<std::shared_ptr<models::SensorReading>>& readings);

  static std::chrono::system_clock::time_point parse_timestamp(
    const std::string& timestamp_str);
};

} // namespace api
