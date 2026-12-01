#pragma once

#include "../common/result.hpp"
#include "../common/uuid.hpp"
#include "../models/alarm.hpp"
#include "../business/alarm_manager.hpp"
#include "../repositories/i_alarm_repository.hpp"
#include <memory>
#include <vector>

namespace services {

class AlarmService {
public:
  AlarmService(
    std::shared_ptr<repositories::IAlarmRepository> alarm_repo,
    std::shared_ptr<business::AlarmManager> alarm_manager);

  // Raise threshold-based alarm
  common::Result<std::shared_ptr<models::Alarm>> raise_threshold_alarm(
    const common::UUID& sensor_id,
    float sensor_value,
    float threshold);

  // Raise critical alarm
  common::Result<std::shared_ptr<models::Alarm>> raise_critical_alarm(
    const common::UUID& source_id,
    models::AlarmSourceType source_type,
    const std::string& message);

  // Raise warning
  common::Result<std::shared_ptr<models::Alarm>> raise_warning(
    const common::UUID& source_id,
    const std::string& message);

  // Acknowledge alarm
  common::Result<void> acknowledge_alarm(
    const common::UUID& alarm_id,
    const std::string& by = "system");

  // Clear alarm
  common::Result<void> clear_alarm(const common::UUID& alarm_id);

  // Get active alarms
  common::Result<std::vector<std::shared_ptr<models::Alarm>>> get_active_alarms() const;

  // Get critical alarms only
  common::Result<std::vector<std::shared_ptr<models::Alarm>>> get_critical_alarms() const;

  // Get alarm history
  common::Result<std::vector<std::shared_ptr<models::Alarm>>> get_alarm_history(
    const std::chrono::system_clock::time_point& from,
    const std::chrono::system_clock::time_point& to,
    int limit = 100) const;

  // Count active alarms
  common::Result<int> get_active_alarm_count() const;

private:
  std::shared_ptr<repositories::IAlarmRepository> alarm_repo_;
  std::shared_ptr<business::AlarmManager> alarm_manager_;
};

} // namespace services
