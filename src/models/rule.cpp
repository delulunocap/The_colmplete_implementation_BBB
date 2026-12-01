#include "rule.hpp"

namespace models {

Rule::Rule(
    const common::UUID& id,
    const common::UUID& sensor_id,
    const common::UUID& output_id,
    RuleOperator op,
    float threshold,
    RuleAction action,
    int priority)
    : id_(id), sensor_id_(sensor_id), output_id_(output_id),
      op_(op), threshold_(threshold), action_(action),
      priority_(priority >= 1 && priority <= 1000 ? priority : 500),
      enabled_(true), created_at_(std::chrono::system_clock::now()) {}

bool Rule::matches(float sensor_value) const {
  if (!enabled_) return false;

  switch (op_) {
    case RuleOperator::GT: return sensor_value > threshold_;
    case RuleOperator::LT: return sensor_value < threshold_;
    case RuleOperator::GTE: return sensor_value >= threshold_;
    case RuleOperator::LTE: return sensor_value <= threshold_;
    case RuleOperator::EQ: return sensor_value == threshold_;
    case RuleOperator::NE: return sensor_value != threshold_;
    default: return false;
  }
}

bool Rule::validate() const {
  return priority_ >= 1 && priority_ <= 1000 && enabled_;
}

} // namespace models
