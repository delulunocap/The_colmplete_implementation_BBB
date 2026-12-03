#pragma once

#include "../common/result.hpp"
#include <memory>
#include <string>
#include <unordered_map>

namespace config {

class ConfigLoader {
 public:
  struct DatabaseConfig {
    std::string path;
    int connection_pool_size = 5;
  };

  struct WebConfig {
    int port = 8080;
    std::string bind_address = "0.0.0.0";
    bool enable_cors = true;
    bool enable_websocket = true;
    int websocket_poll_fallback_interval_ms = 1000;
  };

  struct LoggingConfig {
    std::string level = "info";
    std::string directory = "/var/log/monitoring-control";
    int max_file_size_mb = 10;
    int max_files = 5;
    bool console_output = true;
  };

  struct SensorConfig {
    int poll_interval_min_ms = 100;
    int poll_interval_default_ms = 1000;
    int retry_count = 3;
    int retry_interval_ms = 1000;
    int offline_threshold_failures = 3;
  };

  struct OutputConfig {
    int verify_timeout_ms = 1000;
    std::string initialization_safe_state = "off";
    int manual_command_verify_ms = 1000;
    int rule_command_verify_ms = 1000;
  };

  struct RetentionConfig {
    int readings_days = 30;
    int events_days = 60;
    int alarms_days = 90;
    int cleanup_interval_hours = 24;
  };

  struct DiagnosticsConfig {
    int refresh_interval_ms = 5000;
    int heartbeat_interval_ms = 5000;
    int heartbeat_timeout_ms = 30000;
    int resource_warning_cpu_percent = 70;
    int resource_warning_memory_percent = 60;
    int resource_warning_disk_percent = 100;
  };

  struct DisplayConfig {
    int width = 800;
    int height = 480;
    bool touch_enabled = true;
    int splash_duration_ms = 3000;
    int refresh_interval_ms = 100;
  };

  struct ApiConfig {
    std::string version = "1.0.0";
    std::string base_path = "/api/v1";
    int pagination_default = 100;
    int pagination_max = 1000;
  };

  struct FeaturesConfig {
    bool buzzer_enabled = false;
    bool push_notifications_enabled = false;
  };

  struct DefaultsConfig {
    bool alarm_critical_threshold_enabled = false;
    bool alarm_warning_threshold_enabled = false;
    std::string alarm_severity = "warning";
  };

  struct SystemConfig {
    int max_sensors = 500;
    int max_outputs = 500;
    int max_rules = 1000;
    int event_bus_capacity = 10000;
    int event_queue_critical_reserve_percent = 20;
    int startup_timeout_seconds = 30;
  };

  struct BootstrapConfig {
    DatabaseConfig database;
    WebConfig web;
    LoggingConfig logging;
    SensorConfig sensors;
    OutputConfig outputs;
    RetentionConfig retention;
    DiagnosticsConfig diagnostics;
    DisplayConfig display;
    ApiConfig api;
    FeaturesConfig features;
    DefaultsConfig defaults;
    SystemConfig system;
  };

  static common::Result<BootstrapConfig> load_from_file(
      const std::string& config_path);

  static common::Result<void> validate_config(const BootstrapConfig& config);

 private:
  static common::Result<DatabaseConfig> parse_database(
      const std::string& yaml_content);
  static common::Result<WebConfig> parse_web(const std::string& yaml_content);
  static common::Result<LoggingConfig> parse_logging(
      const std::string& yaml_content);
  static common::Result<SensorConfig> parse_sensors(
      const std::string& yaml_content);
  static common::Result<OutputConfig> parse_outputs(
      const std::string& yaml_content);
  static common::Result<RetentionConfig> parse_retention(
      const std::string& yaml_content);
  static common::Result<DiagnosticsConfig> parse_diagnostics(
      const std::string& yaml_content);
  static common::Result<DisplayConfig> parse_display(
      const std::string& yaml_content);
  static common::Result<ApiConfig> parse_api(const std::string& yaml_content);
  static common::Result<FeaturesConfig> parse_features(
      const std::string& yaml_content);
  static common::Result<DefaultsConfig> parse_defaults(
      const std::string& yaml_content);
  static common::Result<SystemConfig> parse_system(
      const std::string& yaml_content);
};

}  // namespace config
