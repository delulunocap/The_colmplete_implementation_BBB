#pragma once

#include "../common/result.hpp"
#include "../common/uuid.hpp"
#include "../models/sensor.hpp"
#include "../services/monitoring_service.hpp"
#include "response.hpp"
#include <memory>
#include <vector>
#include <string>

namespace api {

class SensorController {
public:
  explicit SensorController(std::shared_ptr<services::MonitoringService> monitoring_service);

  // GET /api/v1/sensors - List all sensors (paginated)
  ApiResponse<std::string> get_sensors(int page = 1, int per_page = 100) const;

  // GET /api/v1/sensors/{id} - Get single sensor
  ApiResponse<std::string> get_sensor(const std::string& sensor_id) const;

  // POST /api/v1/sensors - Create new sensor
  ApiResponse<std::string> create_sensor(const std::string& payload) const;

  // PUT /api/v1/sensors/{id} - Update sensor
  ApiResponse<std::string> update_sensor(
    const std::string& sensor_id,
    const std::string& payload) const;

  // DELETE /api/v1/sensors/{id} - Delete sensor
  ApiResponse<void> delete_sensor(const std::string& sensor_id) const;

  // POST /api/v1/sensors/{id}/enable - Enable sensor
  ApiResponse<void> enable_sensor(const std::string& sensor_id) const;

  // POST /api/v1/sensors/{id}/disable - Disable sensor
  ApiResponse<void> disable_sensor(const std::string& sensor_id) const;

private:
  std::shared_ptr<services::MonitoringService> monitoring_service_;

  static std::string sensor_to_json_string(const std::shared_ptr<models::Sensor>& sensor);
};

} // namespace api
