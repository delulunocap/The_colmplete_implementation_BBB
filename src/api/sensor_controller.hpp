#pragma once

#include "../common/result.hpp"
#include "../models/sensor.hpp"
#include "../models/sensor_reading.hpp"
#include "../repositories/sensor_repository.hpp"
#include "../repositories/reading_repository.hpp"
#include "response.hpp"
#include <memory>
#include <vector>

namespace api {

class SensorController {
 public:
  SensorController(std::shared_ptr<repositories::SensorRepository> sensor_repo,
                   std::shared_ptr<repositories::ReadingRepository> reading_repo);

  struct GetSensorsResponse {
    std::vector<std::shared_ptr<models::Sensor>> sensors;
    PaginatedResponse pagination;
  };

  struct GetReadingsResponse {
    std::vector<std::shared_ptr<models::SensorReading>> readings;
    PaginatedResponse pagination;
  };

  ApiResponse<GetSensorsResponse> get_sensors(int page = 1, int page_size = 100);
  ApiResponse<std::shared_ptr<models::Sensor>> get_sensor(
      const std::string& sensor_id);
  ApiResponse<std::shared_ptr<models::Sensor>> create_sensor(
      const std::shared_ptr<models::Sensor>& sensor);
  ApiResponse<std::shared_ptr<models::Sensor>> update_sensor(
      const std::string& sensor_id,
      const std::shared_ptr<models::Sensor>& sensor);
  ApiResponse<void> delete_sensor(const std::string& sensor_id);

  ApiResponse<GetReadingsResponse> get_readings(const std::string& sensor_id,
                                                 int page = 1,
                                                 int page_size = 100);
  ApiResponse<GetReadingsResponse> get_readings_csv(
      const std::string& sensor_id,
      const std::string& from_time = "",
      const std::string& to_time = "");

 private:
  std::shared_ptr<repositories::SensorRepository> sensor_repo_;
  std::shared_ptr<repositories::ReadingRepository> reading_repo_;

  common::Result<void> validate_sensor(
      const std::shared_ptr<models::Sensor>& sensor);
};

}  // namespace api
