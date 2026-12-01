#include "alarm.hpp"

namespace models {

Alarm::Alarm(
    const common::UUID& id,
    const common::UUID& source_id,
    AlarmSourceType source_type,
    AlarmSeverity severity,
    AlarmState state,
    const std::string& message)
    : id_(id), source_id_(source_id), source_type_(source_type),
      severity_(severity), state_(state), message_(message),
      raised_at_(std::chrono::system_clock::now()) {}

void Alarm::acknowledge(const std::string& by) {
  if (state_ == AlarmState::ACTIVE) {
    state_ = AlarmState::ACKNOWLEDGED;
    acknowledged_at_ = std::chrono::system_clock::now();
    acknowledged_by_ = by;
  }
}

void Alarm::clear() {
  if (state_ != AlarmState::CLEARED) {
    state_ = AlarmState::CLEARED;
    cleared_at_ = std::chrono::system_clock::now();
  }
}

} // namespace models
