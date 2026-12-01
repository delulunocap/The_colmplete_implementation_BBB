#pragma once

#include "../common/result.hpp"
#include "../common/uuid.hpp"
#include "../models/alarm.hpp"
#include <memory>
#include <map>
#include <chrono>

namespace business {

class AlarmManager {
public:
  AlarmManager();
  ~AlarmManager();

  // Raise alarm (< 1 second latency requirement)
  common::Result<std::shared_ptr<models::Alarm>> raise_alarm(
    const common::UUID& source_id,
    models::AlarmSourceType source_type,
    models::AlarmSeverity severity,
    const std::string& message);

  // Acknowledge alarm
  common::Result<void> acknowledge_alarm(
    const common::UUID& alarm_id,
    const std::string& by = "");

  // Clear alarm
  common::Result<void> clear_alarm(const common::UUID& alarm_id);

  // Get alarm by ID
  common::Result<std::shared_ptr<models::Alarm>> get_alarm(
    const common::UUID& alarm_id) const;

  // Get active alarms
  common::Result<std::vector<std::shared_ptr<models::Alarm>>> get_active_alarms() const;

  // Get alarms by severity
  common::Result<std::vector<std::shared_ptr<models::Alarm>>> get_alarms_by_severity(
    models::AlarmSeverity severity) const;

  // Get alarm history
  common::Result<std::vector<std::shared_ptr<models::Alarm>>> get_alarm_history(
    const std::chrono::system_clock::time_point& from,
    const std::chrono::system_clock::time_point& to) const;

private:
  std::map<common::UUID, std::shared_ptr<models::Alarm>> active_alarms_;
  std::vector<std::shared_ptr<models::Alarm>> alarm_history_;

  static constexpr size_t MAX_HISTORY_SIZE = 10000;

  void publish_alarm_raised(const std::shared_ptr<models::Alarm>& alarm);
  void publish_alarm_acknowledged(const std::shared_ptr<models::Alarm>& alarm);
  void publish_alarm_cleared(const std::shared_ptr<models::Alarm>& alarm);
};

} // namespace business
