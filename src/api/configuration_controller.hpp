#pragma once

#include "../common/uuid.hpp"
#include "../services/configuration_service.hpp"
#include "response.hpp"
#include <memory>
#include <string>

namespace api {

class ConfigurationController {
public:
  explicit ConfigurationController(
    std::shared_ptr<services::ConfigurationService> config_service);

  // Settings endpoints
  ApiResponse<std::string> get_all_settings() const;
  ApiResponse<std::string> get_setting(const std::string& key) const;
  ApiResponse<std::string> update_setting(const std::string& key, const std::string& value) const;

  // Sensor management endpoints
  ApiResponse<std::string> create_sensor(
    const std::string& name, const std::string& type,
    const std::string& unit, int polling_interval_ms) const;
  ApiResponse<std::string> update_sensor(const std::string& id, const std::string& name) const;
  ApiResponse<std::string> delete_sensor(const std::string& id) const;

  // Output management endpoints
  ApiResponse<std::string> create_output(
    const std::string& name, const std::string& type,
    const std::string& safe_state) const;
  ApiResponse<std::string> update_output(const std::string& id, const std::string& name) const;
  ApiResponse<std::string> delete_output(const std::string& id) const;

  // Rule management endpoints
  ApiResponse<std::string> create_rule(
    const std::string& sensor_id, const std::string& op,
    double threshold, const std::string& output_id,
    const std::string& action, int priority) const;
  ApiResponse<std::string> update_rule(const std::string& id, int priority) const;
  ApiResponse<std::string> delete_rule(const std::string& id) const;

private:
  std::shared_ptr<services::ConfigurationService> config_service_;
};

} // namespace api
