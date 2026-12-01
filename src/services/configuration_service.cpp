#include "configuration_service.hpp"
#include "../repositories/i_sensor_repository.hpp"
#include "../repositories/i_output_repository.hpp"
#include "../repositories/i_rule_repository.hpp"
#include "../common/logger.hpp"

namespace services {

ConfigurationService::ConfigurationService(
    std::shared_ptr<repositories::ISensorRepository> sensor_repo,
    std::shared_ptr<repositories::IOutputRepository> output_repo,
    std::shared_ptr<repositories::IRuleRepository> rule_repo)
    : sensor_repo_(sensor_repo),
      output_repo_(output_repo),
      rule_repo_(rule_repo) {
  initialize_default_settings();
}

ConfigurationService::~ConfigurationService() {}

void ConfigurationService::initialize_default_settings() {
  settings_["polling_interval_ms"] = {
    "polling_interval_ms", "1000", "int", "polling", false,
    "Sensor polling interval in milliseconds (100-60000)"
  };
  settings_["retention_days"] = {
    "retention_days", "30", "int", "retention", false,
    "Retain sensor readings for N days"
  };
  settings_["alarm_retention_days"] = {
    "alarm_retention_days", "90", "int", "retention", false,
    "Retain alarm records for N days"
  };
  settings_["event_retention_days"] = {
    "event_retention_days", "60", "int", "retention", false,
    "Retain event logs for N days"
  };
  settings_["critical_cpu_threshold"] = {
    "critical_cpu_threshold", "95", "float", "thresholds", false,
    "CPU usage critical threshold (%)"
  };
  settings_["warning_cpu_threshold"] = {
    "warning_cpu_threshold", "80", "float", "thresholds", false,
    "CPU usage warning threshold (%)"
  };
  settings_["critical_memory_mb"] = {
    "critical_memory_mb", "450", "int", "thresholds", false,
    "Memory critical threshold (MB)"
  };
  settings_["warning_memory_mb"] = {
    "warning_memory_mb", "400", "int", "thresholds", false,
    "Memory warning threshold (MB)"
  };
  settings_["logging_level"] = {
    "logging_level", "info", "enum", "logging", false,
    "Log level: debug|info|warning|error"
  };
  settings_["web_port"] = {
    "web_port", "8080", "int", "system", true,
    "Web API port (requires restart)"
  };
}

common::Result<ConfigurationService::SettingMetadata>
ConfigurationService::get_setting(const std::string& key) const {
  auto it = settings_.find(key);
  if (it == settings_.end()) {
    return common::Error(common::ErrorCode::NOT_FOUND, "Setting not found: " + key);
  }
  return it->second;
}

common::Result<std::vector<ConfigurationService::SettingMetadata>>
ConfigurationService::get_all_settings() const {
  std::vector<SettingMetadata> result;
  for (const auto& pair : settings_) {
    result.push_back(pair.second);
  }
  return result;
}

common::Result<void> ConfigurationService::update_setting(
    const std::string& key, const std::string& value) {

  auto validate_result = validate_setting(key, value);
  if (!validate_result.is_ok()) {
    return validate_result;
  }

  auto it = settings_.find(key);
  if (it == settings_.end()) {
    return common::Error(common::ErrorCode::NOT_FOUND, "Setting not found: " + key);
  }

  it->second.value = value;

  common::Logger::info("Configuration",
    "Setting updated: " + key + " = " + value);

  return common::Result<void>();
}

common::Result<void> ConfigurationService::validate_setting(
    const std::string& key, const std::string& value) const {

  auto it = settings_.find(key);
  if (it == settings_.end()) {
    return common::Error(common::ErrorCode::NOT_FOUND, "Setting not found: " + key);
  }

  const auto& metadata = it->second;

  if (metadata.type == "int") {
    try {
      int int_val = std::stoi(value);
      if (key == "polling_interval_ms") {
        return validate_polling_interval(int_val);
      } else if (key.find("retention") != std::string::npos) {
        return validate_retention_period(int_val);
      } else if (key.find("memory") != std::string::npos ||
                 key.find("port") != std::string::npos) {
        if (int_val < 0) {
          return common::Error(common::ErrorCode::INVALID_ARGUMENT, "Value must be >= 0");
        }
      }
    } catch (...) {
      return common::Error(common::ErrorCode::INVALID_ARGUMENT,
                          "Value must be a valid integer");
    }
  } else if (metadata.type == "float") {
    try {
      float float_val = std::stof(value);
      if (float_val < 0.0f || float_val > 100.0f) {
        return common::Error(common::ErrorCode::INVALID_ARGUMENT,
                            "Value must be between 0 and 100");
      }
    } catch (...) {
      return common::Error(common::ErrorCode::INVALID_ARGUMENT,
                          "Value must be a valid float");
    }
  } else if (metadata.type == "enum") {
    if (key == "logging_level") {
      if (value != "debug" && value != "info" &&
          value != "warning" && value != "error") {
        return common::Error(common::ErrorCode::INVALID_ARGUMENT,
                            "Invalid logging level");
      }
    }
  }

  return common::Result<void>();
}

common::Result<std::shared_ptr<models::Sensor>>
ConfigurationService::create_sensor(
    const std::string& name,
    const std::string& type,
    const std::string& unit,
    int polling_interval_ms) {

  if (name.empty() || name.length() > 255) {
    return common::Error(common::ErrorCode::INVALID_ARGUMENT,
                        "Sensor name must be 1-255 characters");
  }

  auto interval_result = validate_polling_interval(polling_interval_ms);
  if (!interval_result.is_ok()) {
    return common::Error(interval_result.error().code(), interval_result.error().message());
  }

  // Convert type string to enum
  models::SensorType sensor_type;
  if (type == "TEMPERATURE") sensor_type = models::SensorType::TEMPERATURE;
  else if (type == "HUMIDITY") sensor_type = models::SensorType::HUMIDITY;
  else if (type == "PRESSURE") sensor_type = models::SensorType::PRESSURE;
  else if (type == "LIGHT") sensor_type = models::SensorType::LIGHT;
  else if (type == "MOTION") sensor_type = models::SensorType::MOTION;
  else if (type == "PROXIMITY") sensor_type = models::SensorType::PROXIMITY;
  else if (type == "CUSTOM") sensor_type = models::SensorType::CUSTOM;
  else {
    return common::Error(common::ErrorCode::INVALID_ARGUMENT,
                        "Invalid sensor type: " + type);
  }

  auto sensor = std::make_shared<models::Sensor>(
    common::UUID::generate(), name, sensor_type, unit, polling_interval_ms);

  common::Logger::info("Configuration",
    "Sensor created: " + name + " (" + sensor->id().to_string() + ")");

  return sensor;
}

common::Result<void> ConfigurationService::update_sensor(
    const common::UUID& id, const std::string& name) {

  if (name.empty() || name.length() > 255) {
    return common::Error(common::ErrorCode::INVALID_ARGUMENT,
                        "Sensor name must be 1-255 characters");
  }

  common::Logger::info("Configuration",
    "Sensor updated: " + id.to_string() + " -> " + name);

  return common::Result<void>();
}

common::Result<void> ConfigurationService::delete_sensor(const common::UUID& id) {
  common::Logger::info("Configuration",
    "Sensor deleted: " + id.to_string());
  return common::Result<void>();
}

common::Result<std::shared_ptr<models::OutputDevice>>
ConfigurationService::create_output(
    const std::string& name,
    const std::string& type,
    const std::string& safe_state) {

  if (name.empty() || name.length() > 255) {
    return common::Error(common::ErrorCode::INVALID_ARGUMENT,
                        "Output name must be 1-255 characters");
  }

  // Convert type string to enum
  models::OutputType output_type;
  if (type == "RELAY") output_type = models::OutputType::RELAY;
  else if (type == "DIGITAL_OUTPUT") output_type = models::OutputType::DIGITAL_OUTPUT;
  else if (type == "PWM_OUTPUT") output_type = models::OutputType::PWM_OUTPUT;
  else if (type == "LED") output_type = models::OutputType::LED;
  else if (type == "BUZZER") output_type = models::OutputType::BUZZER;
  else if (type == "MOTOR") output_type = models::OutputType::MOTOR;
  else {
    return common::Error(common::ErrorCode::INVALID_ARGUMENT,
                        "Invalid output type: " + type);
  }

  // Convert safe_state string to enum
  models::OutputState out_safe_state;
  if (safe_state == "OFF") out_safe_state = models::OutputState::OFF;
  else if (safe_state == "ON") out_safe_state = models::OutputState::ON;
  else if (safe_state == "DISABLED") out_safe_state = models::OutputState::DISABLED;
  else {
    return common::Error(common::ErrorCode::INVALID_ARGUMENT,
                        "Invalid safe state: " + safe_state);
  }

  auto output = std::make_shared<models::OutputDevice>(
    common::UUID::generate(), name, output_type, true,
    models::OutputState::OFF, out_safe_state);

  common::Logger::info("Configuration",
    "Output created: " + name + " (" + output->id().to_string() + ")");

  return output;
}

common::Result<void> ConfigurationService::update_output(
    const common::UUID& id, const std::string& name) {

  if (name.empty() || name.length() > 255) {
    return common::Error(common::ErrorCode::INVALID_ARGUMENT,
                        "Output name must be 1-255 characters");
  }

  common::Logger::info("Configuration",
    "Output updated: " + id.to_string() + " -> " + name);

  return common::Result<void>();
}

common::Result<void> ConfigurationService::delete_output(const common::UUID& id) {
  common::Logger::info("Configuration",
    "Output deleted: " + id.to_string());
  return common::Result<void>();
}

common::Result<std::shared_ptr<models::Rule>>
ConfigurationService::create_rule(
    const common::UUID& sensor_id,
    const std::string& op_str,
    double threshold,
    const common::UUID& output_id,
    const std::string& action_str,
    int priority) {

  auto threshold_result = validate_threshold(threshold);
  if (!threshold_result.is_ok()) {
    return common::Error(threshold_result.error().code(), threshold_result.error().message());
  }

  if (priority < 1 || priority > 10) {
    return common::Error(common::ErrorCode::INVALID_ARGUMENT,
                        "Priority must be 1-10");
  }

  // Convert operator string to enum
  models::RuleOperator op;
  if (op_str == "GT") op = models::RuleOperator::GT;
  else if (op_str == "LT") op = models::RuleOperator::LT;
  else if (op_str == "GTE") op = models::RuleOperator::GTE;
  else if (op_str == "LTE") op = models::RuleOperator::LTE;
  else if (op_str == "EQ") op = models::RuleOperator::EQ;
  else if (op_str == "NE") op = models::RuleOperator::NE;
  else {
    return common::Error(common::ErrorCode::INVALID_ARGUMENT,
                        "Invalid operator: " + op_str);
  }

  // Convert action string to enum
  models::RuleAction action;
  if (action_str == "ON") action = models::RuleAction::ON;
  else if (action_str == "OFF") action = models::RuleAction::OFF;
  else if (action_str == "TOGGLE") action = models::RuleAction::TOGGLE;
  else {
    return common::Error(common::ErrorCode::INVALID_ARGUMENT,
                        "Invalid action: " + action_str);
  }

  auto rule = std::make_shared<models::Rule>(
    common::UUID::generate(), sensor_id, output_id, op,
    static_cast<float>(threshold), action, priority);

  common::Logger::info("Configuration",
    "Rule created: " + rule->id().to_string() + " (priority: " +
    std::to_string(priority) + ")");

  return rule;
}

common::Result<void> ConfigurationService::update_rule(
    const common::UUID& id, int priority) {

  if (priority < 1 || priority > 10) {
    return common::Error(common::ErrorCode::INVALID_ARGUMENT,
                        "Priority must be 1-10");
  }

  common::Logger::info("Configuration",
    "Rule updated: " + id.to_string() + " (priority: " +
    std::to_string(priority) + ")");

  return common::Result<void>();
}

common::Result<void> ConfigurationService::delete_rule(const common::UUID& id) {
  common::Logger::info("Configuration",
    "Rule deleted: " + id.to_string());
  return common::Result<void>();
}

common::Result<void> ConfigurationService::validate_polling_interval(int ms) const {
  if (ms < 100 || ms > 60000) {
    return common::Error(common::ErrorCode::INVALID_ARGUMENT,
                        "Polling interval must be 100-60000 ms");
  }
  return common::Result<void>();
}

common::Result<void> ConfigurationService::validate_retention_period(int days) const {
  if (days < 1 || days > 3650) {
    return common::Error(common::ErrorCode::INVALID_ARGUMENT,
                        "Retention period must be 1-3650 days");
  }
  return common::Result<void>();
}

common::Result<void> ConfigurationService::validate_threshold(double threshold) const {
  if (threshold < -1000.0 || threshold > 1000.0) {
    return common::Error(common::ErrorCode::INVALID_ARGUMENT,
                        "Threshold must be between -1000 and 1000");
  }
  return common::Result<void>();
}

} // namespace services
