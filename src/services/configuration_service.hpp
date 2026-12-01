#pragma once

#include "../common/result.hpp"
#include "../models/sensor.hpp"
#include "../models/output_device.hpp"
#include "../models/rule.hpp"
#include <memory>
#include <string>
#include <map>
#include <memory>

namespace repositories {
class ISensorRepository;
class IOutputRepository;
class IRuleRepository;
}

namespace services {

class ConfigurationService {
public:
  struct SettingMetadata {
    std::string key;
    std::string value;
    std::string type;      // string | int | float | bool | enum
    std::string category;  // thresholds | polling | retention | logging | system
    bool requires_restart = false;
    std::string description;
  };

  explicit ConfigurationService(
    std::shared_ptr<repositories::ISensorRepository> sensor_repo,
    std::shared_ptr<repositories::IOutputRepository> output_repo,
    std::shared_ptr<repositories::IRuleRepository> rule_repo);

  ~ConfigurationService();

  // Setting management
  common::Result<SettingMetadata> get_setting(const std::string& key) const;
  common::Result<std::vector<SettingMetadata>> get_all_settings() const;
  common::Result<void> update_setting(const std::string& key, const std::string& value);
  common::Result<void> validate_setting(const std::string& key, const std::string& value) const;

  // Sensor management
  common::Result<std::shared_ptr<models::Sensor>> create_sensor(
    const std::string& name,
    const std::string& type,
    const std::string& unit,
    int polling_interval_ms);
  common::Result<void> update_sensor(const common::UUID& id, const std::string& name);
  common::Result<void> delete_sensor(const common::UUID& id);

  // Output management
  common::Result<std::shared_ptr<models::OutputDevice>> create_output(
    const std::string& name,
    const std::string& type,
    const std::string& safe_state);
  common::Result<void> update_output(const common::UUID& id, const std::string& name);
  common::Result<void> delete_output(const common::UUID& id);

  // Rule management
  common::Result<std::shared_ptr<models::Rule>> create_rule(
    const common::UUID& sensor_id,
    const std::string& op_str,
    double threshold,
    const common::UUID& output_id,
    const std::string& action_str,
    int priority);
  common::Result<void> update_rule(const common::UUID& id, int priority);
  common::Result<void> delete_rule(const common::UUID& id);

private:
  std::shared_ptr<repositories::ISensorRepository> sensor_repo_;
  std::shared_ptr<repositories::IOutputRepository> output_repo_;
  std::shared_ptr<repositories::IRuleRepository> rule_repo_;

  std::map<std::string, SettingMetadata> settings_;

  void initialize_default_settings();
  common::Result<void> validate_polling_interval(int ms) const;
  common::Result<void> validate_retention_period(int days) const;
  common::Result<void> validate_threshold(double threshold) const;
};

} // namespace services
