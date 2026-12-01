#pragma once

#include "../common/uuid.hpp"
#include <string>
#include <chrono>

namespace models {

enum class RuleOperator {
  GT,   // Greater than
  LT,   // Less than
  GTE,  // Greater than or equal
  LTE,  // Less than or equal
  EQ,   // Equal
  NE    // Not equal
};

enum class RuleAction {
  ON,
  OFF,
  TOGGLE
};

class Rule {
public:
  Rule(
    const common::UUID& id,
    const common::UUID& sensor_id,
    const common::UUID& output_id,
    RuleOperator op,
    float threshold,
    RuleAction action,
    int priority = 500
  );

  const common::UUID& id() const { return id_; }
  const common::UUID& sensor_id() const { return sensor_id_; }
  const common::UUID& output_id() const { return output_id_; }
  RuleOperator operator_() const { return operator_; }
  float threshold() const { return threshold_; }
  RuleAction action() const { return action_; }
  int priority() const { return priority_; }
  bool enabled() const { return enabled_; }
  const std::string& name() const { return name_; }
  const std::chrono::system_clock::time_point& created_at() const { return created_at_; }

  void set_enabled(bool enabled) { enabled_ = enabled; }
  void set_name(const std::string& name) { name_ = name; }

  bool matches(float sensor_value) const;
  bool validate() const;

private:
  common::UUID id_;
  common::UUID sensor_id_;
  common::UUID output_id_;
  RuleOperator operator_;
  float threshold_;
  RuleAction action_;
  int priority_;  // 1-1000
  bool enabled_;
  std::string name_;
  std::chrono::system_clock::time_point created_at_;
};

} // namespace models
