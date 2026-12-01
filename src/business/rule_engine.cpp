#include "rule_engine.hpp"
#include <algorithm>

namespace business {

RuleEngine::RuleEngine() {}

RuleEngine::~RuleEngine() {}

common::Result<void> RuleEngine::register_rule(
    const std::shared_ptr<models::Rule>& rule) {

  if (!rule || !rule->validate()) {
    return common::Error(common::ErrorCode::INVALID_ARGUMENT, "Invalid rule");
  }

  rules_[rule->id()] = rule;
  sensor_rules_[rule->sensor_id()].push_back(rule->id());
  output_rules_[rule->output_id()].push_back(rule->id());

  return common::Result<void>();
}

common::Result<void> RuleEngine::enable_rule(const common::UUID& rule_id) {
  auto it = rules_.find(rule_id);
  if (it == rules_.end()) {
    return common::Error(common::ErrorCode::NOT_FOUND, "Rule not found");
  }

  it->second->set_enabled(true);
  return common::Result<void>();
}

common::Result<void> RuleEngine::disable_rule(const common::UUID& rule_id) {
  auto it = rules_.find(rule_id);
  if (it == rules_.end()) {
    return common::Error(common::ErrorCode::NOT_FOUND, "Rule not found");
  }

  it->second->set_enabled(false);
  return common::Result<void>();
}

common::Result<std::vector<std::shared_ptr<models::Rule>>>
RuleEngine::evaluate_reading(
    const std::shared_ptr<models::SensorReading>& reading) {

  if (!reading) {
    return common::Error(common::ErrorCode::INVALID_ARGUMENT, "Invalid reading");
  }

  auto it = sensor_rules_.find(reading->sensor_id());
  if (it == sensor_rules_.end()) {
    return std::vector<std::shared_ptr<models::Rule>>();
  }

  std::vector<std::shared_ptr<models::Rule>> matched_rules;

  for (const auto& rule_id : it->second) {
    auto rule_it = rules_.find(rule_id);
    if (rule_it != rules_.end() && rule_it->second->matches(reading->value())) {
      matched_rules.push_back(rule_it->second);
      publish_rule_triggered(rule_it->second, reading);
    }
  }

  // Sort by priority (descending)
  return sort_by_priority(matched_rules);
}

common::Result<std::vector<std::shared_ptr<models::Rule>>>
RuleEngine::get_all_rules() const {

  std::vector<std::shared_ptr<models::Rule>> result;
  for (const auto& pair : rules_) {
    result.push_back(pair.second);
  }
  return result;
}

common::Result<std::vector<std::shared_ptr<models::Rule>>>
RuleEngine::get_rules_for_sensor(const common::UUID& sensor_id) const {

  std::vector<std::shared_ptr<models::Rule>> result;
  auto it = sensor_rules_.find(sensor_id);
  if (it != sensor_rules_.end()) {
    for (const auto& rule_id : it->second) {
      auto rule_it = rules_.find(rule_id);
      if (rule_it != rules_.end()) {
        result.push_back(rule_it->second);
      }
    }
  }
  return result;
}

common::Result<std::vector<std::shared_ptr<models::Rule>>>
RuleEngine::get_rules_for_output(const common::UUID& output_id) const {

  std::vector<std::shared_ptr<models::Rule>> result;
  auto it = output_rules_.find(output_id);
  if (it != output_rules_.end()) {
    for (const auto& rule_id : it->second) {
      auto rule_it = rules_.find(rule_id);
      if (rule_it != rules_.end()) {
        result.push_back(rule_it->second);
      }
    }
  }
  return result;
}

void RuleEngine::publish_rule_triggered(
    const std::shared_ptr<models::Rule>& rule,
    const std::shared_ptr<models::SensorReading>& reading) {
  // TODO: Publish event to Event Bus
}

void RuleEngine::publish_rule_executed(
    const std::shared_ptr<models::Rule>& rule,
    models::OutputState target_state) {
  // TODO: Publish event to Event Bus
}

std::vector<std::shared_ptr<models::Rule>> RuleEngine::sort_by_priority(
    const std::vector<std::shared_ptr<models::Rule>>& rules) {

  auto result = rules;
  std::sort(result.begin(), result.end(),
    [](const std::shared_ptr<models::Rule>& a,
       const std::shared_ptr<models::Rule>& b) {
      // Higher priority first
      if (a->priority() != b->priority()) {
        return a->priority() > b->priority();
      }
      // Earlier creation time breaks ties
      return a->created_at() < b->created_at();
    });
  return result;
}

} // namespace business
