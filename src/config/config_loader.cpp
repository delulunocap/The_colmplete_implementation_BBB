#include "config_loader.hpp"
#include "../common/logger.hpp"
#include <fstream>
#include <sstream>
#include <yaml-cpp/yaml.h>

namespace config {

common::Result<ConfigLoader::BootstrapConfig> ConfigLoader::load_from_file(
    const std::string& config_path) {
  std::ifstream file(config_path);
  if (!file.is_open()) {
    common::Logger::error("Cannot open config file: %s", config_path.c_str());
    return common::Error(common::ErrorCode::NOT_FOUND,
                         "Config file not found: " + config_path);
  }

  std::stringstream buffer;
  buffer << file.rdbuf();
  std::string yaml_content = buffer.str();

  try {
    YAML::Node config = YAML::Load(yaml_content);

    BootstrapConfig result;

    // Parse each section with error handling
    auto db_result = parse_database(yaml_content);
    if (!db_result.is_ok()) return db_result.error();
    result.database = db_result.value();

    auto web_result = parse_web(yaml_content);
    if (!web_result.is_ok()) return web_result.error();
    result.web = web_result.value();

    auto logging_result = parse_logging(yaml_content);
    if (!logging_result.is_ok()) return logging_result.error();
    result.logging = logging_result.value();

    auto sensors_result = parse_sensors(yaml_content);
    if (!sensors_result.is_ok()) return sensors_result.error();
    result.sensors = sensors_result.value();

    auto outputs_result = parse_outputs(yaml_content);
    if (!outputs_result.is_ok()) return outputs_result.error();
    result.outputs = outputs_result.value();

    auto retention_result = parse_retention(yaml_content);
    if (!retention_result.is_ok()) return retention_result.error();
    result.retention = retention_result.value();

    auto diagnostics_result = parse_diagnostics(yaml_content);
    if (!diagnostics_result.is_ok()) return diagnostics_result.error();
    result.diagnostics = diagnostics_result.value();

    auto display_result = parse_display(yaml_content);
    if (!display_result.is_ok()) return display_result.error();
    result.display = display_result.value();

    auto api_result = parse_api(yaml_content);
    if (!api_result.is_ok()) return api_result.error();
    result.api = api_result.value();

    auto features_result = parse_features(yaml_content);
    if (!features_result.is_ok()) return features_result.error();
    result.features = features_result.value();

    auto defaults_result = parse_defaults(yaml_content);
    if (!defaults_result.is_ok()) return defaults_result.error();
    result.defaults = defaults_result.value();

    auto system_result = parse_system(yaml_content);
    if (!system_result.is_ok()) return system_result.error();
    result.system = system_result.value();

    // Validate entire config
    auto validate_result = validate_config(result);
    if (!validate_result.is_ok()) return validate_result.error();

    common::Logger::info("Config loaded successfully from %s",
                         config_path.c_str());
    return result;

  } catch (const YAML::Exception& e) {
    common::Logger::error("YAML parse error: %s", e.what());
    return common::Error(common::ErrorCode::INVALID_ARGUMENT,
                         "YAML parse error: " + std::string(e.what()));
  }
}

common::Result<void> ConfigLoader::validate_config(
    const BootstrapConfig& config) {
  // Validate database config
  if (config.database.path.empty()) {
    return common::Error(common::ErrorCode::INVALID_ARGUMENT,
                         "Database path cannot be empty");
  }
  if (config.database.connection_pool_size < 1 ||
      config.database.connection_pool_size > 20) {
    return common::Error(common::ErrorCode::INVALID_ARGUMENT,
                         "Connection pool size must be 1-20");
  }

  // Validate web config
  if (config.web.port < 1 || config.web.port > 65535) {
    return common::Error(common::ErrorCode::INVALID_ARGUMENT,
                         "Web port must be 1-65535");
  }

  // Validate sensor config
  if (config.sensors.poll_interval_min_ms < 10) {
    return common::Error(common::ErrorCode::INVALID_ARGUMENT,
                         "Min poll interval must be >= 10ms");
  }
  if (config.sensors.poll_interval_default_ms <
      config.sensors.poll_interval_min_ms) {
    return common::Error(common::ErrorCode::INVALID_ARGUMENT,
                         "Default poll interval must be >= min poll interval");
  }

  // Validate system config
  if (config.system.max_sensors < 1 || config.system.max_sensors > 10000) {
    return common::Error(common::ErrorCode::INVALID_ARGUMENT,
                         "Max sensors must be 1-10000");
  }
  if (config.system.event_bus_capacity < 100) {
    return common::Error(common::ErrorCode::INVALID_ARGUMENT,
                         "Event bus capacity must be >= 100");
  }

  common::Logger::info("Config validation passed");
  return common::Result<void>();
}

common::Result<ConfigLoader::DatabaseConfig> ConfigLoader::parse_database(
    const std::string& yaml_content) {
  try {
    YAML::Node config = YAML::Load(yaml_content);
    YAML::Node db = config["database"];

    DatabaseConfig result;
    if (db["path"]) result.path = db["path"].as<std::string>();
    if (db["connection_pool_size"])
      result.connection_pool_size =
          db["connection_pool_size"].as<int>();

    return result;
  } catch (const YAML::Exception& e) {
    return common::Error(common::ErrorCode::INVALID_ARGUMENT,
                         "Failed to parse database config");
  }
}

common::Result<ConfigLoader::WebConfig> ConfigLoader::parse_web(
    const std::string& yaml_content) {
  try {
    YAML::Node config = YAML::Load(yaml_content);
    YAML::Node web = config["web"];

    WebConfig result;
    if (web["port"]) result.port = web["port"].as<int>();
    if (web["bind_address"])
      result.bind_address = web["bind_address"].as<std::string>();
    if (web["enable_cors"]) result.enable_cors = web["enable_cors"].as<bool>();
    if (web["enable_websocket"])
      result.enable_websocket = web["enable_websocket"].as<bool>();
    if (web["websocket_poll_fallback_interval_ms"])
      result.websocket_poll_fallback_interval_ms =
          web["websocket_poll_fallback_interval_ms"].as<int>();

    return result;
  } catch (const YAML::Exception& e) {
    return common::Error(common::ErrorCode::INVALID_ARGUMENT,
                         "Failed to parse web config");
  }
}

common::Result<ConfigLoader::LoggingConfig> ConfigLoader::parse_logging(
    const std::string& yaml_content) {
  try {
    YAML::Node config = YAML::Load(yaml_content);
    YAML::Node logging = config["logging"];

    LoggingConfig result;
    if (logging["level"]) result.level = logging["level"].as<std::string>();
    if (logging["directory"])
      result.directory = logging["directory"].as<std::string>();
    if (logging["max_file_size_mb"])
      result.max_file_size_mb = logging["max_file_size_mb"].as<int>();
    if (logging["max_files"])
      result.max_files = logging["max_files"].as<int>();
    if (logging["console_output"])
      result.console_output = logging["console_output"].as<bool>();

    return result;
  } catch (const YAML::Exception& e) {
    return common::Error(common::ErrorCode::INVALID_ARGUMENT,
                         "Failed to parse logging config");
  }
}

common::Result<ConfigLoader::SensorConfig> ConfigLoader::parse_sensors(
    const std::string& yaml_content) {
  try {
    YAML::Node config = YAML::Load(yaml_content);
    YAML::Node sensors = config["sensors"];

    SensorConfig result;
    if (sensors["poll_interval_min_ms"])
      result.poll_interval_min_ms =
          sensors["poll_interval_min_ms"].as<int>();
    if (sensors["poll_interval_default_ms"])
      result.poll_interval_default_ms =
          sensors["poll_interval_default_ms"].as<int>();
    if (sensors["retry_count"])
      result.retry_count = sensors["retry_count"].as<int>();
    if (sensors["retry_interval_ms"])
      result.retry_interval_ms = sensors["retry_interval_ms"].as<int>();
    if (sensors["offline_threshold_failures"])
      result.offline_threshold_failures =
          sensors["offline_threshold_failures"].as<int>();

    return result;
  } catch (const YAML::Exception& e) {
    return common::Error(common::ErrorCode::INVALID_ARGUMENT,
                         "Failed to parse sensors config");
  }
}

common::Result<ConfigLoader::OutputConfig> ConfigLoader::parse_outputs(
    const std::string& yaml_content) {
  try {
    YAML::Node config = YAML::Load(yaml_content);
    YAML::Node outputs = config["outputs"];

    OutputConfig result;
    if (outputs["verify_timeout_ms"])
      result.verify_timeout_ms = outputs["verify_timeout_ms"].as<int>();
    if (outputs["initialization_safe_state"])
      result.initialization_safe_state =
          outputs["initialization_safe_state"].as<std::string>();
    if (outputs["manual_command_verify_ms"])
      result.manual_command_verify_ms =
          outputs["manual_command_verify_ms"].as<int>();
    if (outputs["rule_command_verify_ms"])
      result.rule_command_verify_ms =
          outputs["rule_command_verify_ms"].as<int>();

    return result;
  } catch (const YAML::Exception& e) {
    return common::Error(common::ErrorCode::INVALID_ARGUMENT,
                         "Failed to parse outputs config");
  }
}

common::Result<ConfigLoader::RetentionConfig> ConfigLoader::parse_retention(
    const std::string& yaml_content) {
  try {
    YAML::Node config = YAML::Load(yaml_content);
    YAML::Node retention = config["retention"];

    RetentionConfig result;
    if (retention["readings_days"])
      result.readings_days = retention["readings_days"].as<int>();
    if (retention["events_days"])
      result.events_days = retention["events_days"].as<int>();
    if (retention["alarms_days"])
      result.alarms_days = retention["alarms_days"].as<int>();
    if (retention["cleanup_interval_hours"])
      result.cleanup_interval_hours =
          retention["cleanup_interval_hours"].as<int>();

    return result;
  } catch (const YAML::Exception& e) {
    return common::Error(common::ErrorCode::INVALID_ARGUMENT,
                         "Failed to parse retention config");
  }
}

common::Result<ConfigLoader::DiagnosticsConfig> ConfigLoader::parse_diagnostics(
    const std::string& yaml_content) {
  try {
    YAML::Node config = YAML::Load(yaml_content);
    YAML::Node diagnostics = config["diagnostics"];

    DiagnosticsConfig result;
    if (diagnostics["refresh_interval_ms"])
      result.refresh_interval_ms = diagnostics["refresh_interval_ms"].as<int>();
    if (diagnostics["heartbeat_interval_ms"])
      result.heartbeat_interval_ms =
          diagnostics["heartbeat_interval_ms"].as<int>();
    if (diagnostics["heartbeat_timeout_ms"])
      result.heartbeat_timeout_ms =
          diagnostics["heartbeat_timeout_ms"].as<int>();
    if (diagnostics["resource_warning_cpu_percent"])
      result.resource_warning_cpu_percent =
          diagnostics["resource_warning_cpu_percent"].as<int>();
    if (diagnostics["resource_warning_memory_percent"])
      result.resource_warning_memory_percent =
          diagnostics["resource_warning_memory_percent"].as<int>();
    if (diagnostics["resource_warning_disk_percent"])
      result.resource_warning_disk_percent =
          diagnostics["resource_warning_disk_percent"].as<int>();

    return result;
  } catch (const YAML::Exception& e) {
    return common::Error(common::ErrorCode::INVALID_ARGUMENT,
                         "Failed to parse diagnostics config");
  }
}

common::Result<ConfigLoader::DisplayConfig> ConfigLoader::parse_display(
    const std::string& yaml_content) {
  try {
    YAML::Node config = YAML::Load(yaml_content);
    YAML::Node display = config["display"];

    DisplayConfig result;
    if (display["width"]) result.width = display["width"].as<int>();
    if (display["height"]) result.height = display["height"].as<int>();
    if (display["touch_enabled"])
      result.touch_enabled = display["touch_enabled"].as<bool>();
    if (display["splash_duration_ms"])
      result.splash_duration_ms = display["splash_duration_ms"].as<int>();
    if (display["refresh_interval_ms"])
      result.refresh_interval_ms = display["refresh_interval_ms"].as<int>();

    return result;
  } catch (const YAML::Exception& e) {
    return common::Error(common::ErrorCode::INVALID_ARGUMENT,
                         "Failed to parse display config");
  }
}

common::Result<ConfigLoader::ApiConfig> ConfigLoader::parse_api(
    const std::string& yaml_content) {
  try {
    YAML::Node config = YAML::Load(yaml_content);
    YAML::Node api = config["api"];

    ApiConfig result;
    if (api["version"]) result.version = api["version"].as<std::string>();
    if (api["base_path"]) result.base_path = api["base_path"].as<std::string>();
    if (api["pagination_default"])
      result.pagination_default = api["pagination_default"].as<int>();
    if (api["pagination_max"])
      result.pagination_max = api["pagination_max"].as<int>();

    return result;
  } catch (const YAML::Exception& e) {
    return common::Error(common::ErrorCode::INVALID_ARGUMENT,
                         "Failed to parse api config");
  }
}

common::Result<ConfigLoader::FeaturesConfig> ConfigLoader::parse_features(
    const std::string& yaml_content) {
  try {
    YAML::Node config = YAML::Load(yaml_content);
    YAML::Node features = config["features"];

    FeaturesConfig result;
    if (features["buzzer_enabled"])
      result.buzzer_enabled = features["buzzer_enabled"].as<bool>();
    if (features["push_notifications_enabled"])
      result.push_notifications_enabled =
          features["push_notifications_enabled"].as<bool>();

    return result;
  } catch (const YAML::Exception& e) {
    return common::Error(common::ErrorCode::INVALID_ARGUMENT,
                         "Failed to parse features config");
  }
}

common::Result<ConfigLoader::DefaultsConfig> ConfigLoader::parse_defaults(
    const std::string& yaml_content) {
  try {
    YAML::Node config = YAML::Load(yaml_content);
    YAML::Node defaults = config["defaults"];

    DefaultsConfig result;
    if (defaults["alarm_critical_threshold_enabled"])
      result.alarm_critical_threshold_enabled =
          defaults["alarm_critical_threshold_enabled"].as<bool>();
    if (defaults["alarm_warning_threshold_enabled"])
      result.alarm_warning_threshold_enabled =
          defaults["alarm_warning_threshold_enabled"].as<bool>();
    if (defaults["alarm_severity"])
      result.alarm_severity = defaults["alarm_severity"].as<std::string>();

    return result;
  } catch (const YAML::Exception& e) {
    return common::Error(common::ErrorCode::INVALID_ARGUMENT,
                         "Failed to parse defaults config");
  }
}

common::Result<ConfigLoader::SystemConfig> ConfigLoader::parse_system(
    const std::string& yaml_content) {
  try {
    YAML::Node config = YAML::Load(yaml_content);
    YAML::Node system = config["system"];

    SystemConfig result;
    if (system["max_sensors"]) result.max_sensors = system["max_sensors"].as<int>();
    if (system["max_outputs"]) result.max_outputs = system["max_outputs"].as<int>();
    if (system["max_rules"]) result.max_rules = system["max_rules"].as<int>();
    if (system["event_bus_capacity"])
      result.event_bus_capacity = system["event_bus_capacity"].as<int>();
    if (system["event_queue_critical_reserve_percent"])
      result.event_queue_critical_reserve_percent =
          system["event_queue_critical_reserve_percent"].as<int>();
    if (system["startup_timeout_seconds"])
      result.startup_timeout_seconds =
          system["startup_timeout_seconds"].as<int>();

    return result;
  } catch (const YAML::Exception& e) {
    return common::Error(common::ErrorCode::INVALID_ARGUMENT,
                         "Failed to parse system config");
  }
}

}  // namespace config
