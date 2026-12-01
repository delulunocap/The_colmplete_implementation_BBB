#include "alarm_manager.hpp"

namespace business {

AlarmManager::AlarmManager() {}

AlarmManager::~AlarmManager() {}

common::Result<std::shared_ptr<models::Alarm>> AlarmManager::raise_alarm(
    const common::UUID& source_id,
    models::AlarmSourceType source_type,
    models::AlarmSeverity severity,
    const std::string& message) {

  auto alarm = std::make_shared<models::Alarm>(
    common::UUID::generate(),
    source_id,
    source_type,
    severity,
    models::AlarmState::ACTIVE,
    message
  );

  active_alarms_[alarm->id()] = alarm;
  alarm_history_.push_back(alarm);

  // Keep history bounded
  if (alarm_history_.size() > MAX_HISTORY_SIZE) {
    alarm_history_.erase(alarm_history_.begin());
  }

  publish_alarm_raised(alarm);
  return alarm;
}

common::Result<void> AlarmManager::acknowledge_alarm(
    const common::UUID& alarm_id,
    const std::string& by) {

  auto it = active_alarms_.find(alarm_id);
  if (it == active_alarms_.end()) {
    return common::Error(common::ErrorCode::NOT_FOUND, "Alarm not found");
  }

  it->second->acknowledge(by);
  publish_alarm_acknowledged(it->second);
  return common::Result<void>();
}

common::Result<void> AlarmManager::clear_alarm(const common::UUID& alarm_id) {
  auto it = active_alarms_.find(alarm_id);
  if (it == active_alarms_.end()) {
    return common::Error(common::ErrorCode::NOT_FOUND, "Alarm not found");
  }

  it->second->clear();
  publish_alarm_cleared(it->second);

  // Keep in history but remove from active
  active_alarms_.erase(it);
  return common::Result<void>();
}

common::Result<std::shared_ptr<models::Alarm>> AlarmManager::get_alarm(
    const common::UUID& alarm_id) const {

  auto it = active_alarms_.find(alarm_id);
  if (it == active_alarms_.end()) {
    return common::Error(common::ErrorCode::NOT_FOUND, "Alarm not found");
  }

  return it->second;
}

common::Result<std::vector<std::shared_ptr<models::Alarm>>>
AlarmManager::get_active_alarms() const {

  std::vector<std::shared_ptr<models::Alarm>> result;
  for (const auto& pair : active_alarms_) {
    result.push_back(pair.second);
  }
  return result;
}

common::Result<std::vector<std::shared_ptr<models::Alarm>>>
AlarmManager::get_alarms_by_severity(models::AlarmSeverity severity) const {

  std::vector<std::shared_ptr<models::Alarm>> result;
  for (const auto& pair : active_alarms_) {
    if (pair.second->severity() == severity) {
      result.push_back(pair.second);
    }
  }
  return result;
}

common::Result<std::vector<std::shared_ptr<models::Alarm>>>
AlarmManager::get_alarm_history(
    const std::chrono::system_clock::time_point& from,
    const std::chrono::system_clock::time_point& to) const {

  std::vector<std::shared_ptr<models::Alarm>> result;
  for (const auto& alarm : alarm_history_) {
    if (alarm->raised_at() >= from && alarm->raised_at() <= to) {
      result.push_back(alarm);
    }
  }
  return result;
}

void AlarmManager::publish_alarm_raised(const std::shared_ptr<models::Alarm>& alarm) {
  // TODO: Publish event to Event Bus (CRITICAL flag = true)
}

void AlarmManager::publish_alarm_acknowledged(const std::shared_ptr<models::Alarm>& alarm) {
  // TODO: Publish event to Event Bus
}

void AlarmManager::publish_alarm_cleared(const std::shared_ptr<models::Alarm>& alarm) {
  // TODO: Publish event to Event Bus
}

} // namespace business
