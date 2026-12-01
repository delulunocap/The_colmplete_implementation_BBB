#pragma once

#include "../common/result.hpp"
#include "../common/uuid.hpp"
#include "../models/rule.hpp"
#include "../models/sensor_reading.hpp"
#include "../models/output_device.hpp"
#include <memory>
#include <vector>
#include <map>

namespace business {

class RuleEngine {
public:
  RuleEngine();
  ~RuleEngine();

  // Register a rule
  common::Result<void> register_rule(const std::shared_ptr<models::Rule>& rule);

  // Enable/disable rule
  common::Result<void> enable_rule(const common::UUID& rule_id);
  common::Result<void> disable_rule(const common::UUID& rule_id);

  // Evaluate all rules for a sensor reading
  // Returns list of output actions to execute (sorted by priority, ties broken by creation time)
  common::Result<std::vector<std::shared_ptr<models::Rule>>> evaluate_reading(
    const std::shared_ptr<models::SensorReading>& reading);

  // Get all rules
  common::Result<std::vector<std::shared_ptr<models::Rule>>> get_all_rules() const;

  // Get rules for a sensor
  common::Result<std::vector<std::shared_ptr<models::Rule>>> get_rules_for_sensor(
    const common::UUID& sensor_id) const;

  // Get rules for an output
  common::Result<std::vector<std::shared_ptr<models::Rule>>> get_rules_for_output(
    const common::UUID& output_id) const;

private:
  std::map<common::UUID, std::shared_ptr<models::Rule>> rules_;
  std::map<common::UUID, std::vector<common::UUID>> sensor_rules_;  // sensor_id → rule_ids
  std::map<common::UUID, std::vector<common::UUID>> output_rules_;  // output_id → rule_ids

  void publish_rule_triggered(
    const std::shared_ptr<models::Rule>& rule,
    const std::shared_ptr<models::SensorReading>& reading);

  void publish_rule_executed(
    const std::shared_ptr<models::Rule>& rule,
    models::OutputState target_state);

  // Sort rules by priority (descending) and creation time (ascending)
  static std::vector<std::shared_ptr<models::Rule>> sort_by_priority(
    const std::vector<std::shared_ptr<models::Rule>>& rules);
};

} // namespace business
