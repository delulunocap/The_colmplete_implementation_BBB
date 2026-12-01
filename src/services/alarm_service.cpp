#include "alarm_service.hpp"

namespace services {

AlarmService::AlarmService(
    std::shared_ptr<repositories::IAlarmRepository> alarm_repo,
    std::shared_ptr<business::AlarmManager> alarm_manager)
    : alarm_repo_(alarm_repo), alarm_manager_(alarm_manager) {}

common::Result<std::shared_ptr<models::Alarm>> AlarmService::raise_threshold_alarm(
    const common::UUID& sensor_id,
    float sensor_value,
    float threshold) {

  std::string message = "Sensor value " + std::to_string(sensor_value) +
                       " exceeded threshold " + std::to_string(threshold);

  return alarm_manager_->raise_alarm(
    sensor_id,
    models::AlarmSourceType::SENSOR,
    models::AlarmSeverity::WARNING,
    message
  );
}

common::Result<std::shared_ptr<models::Alarm>> AlarmService::raise_critical_alarm(
    const common::UUID& source_id,
    models::AlarmSourceType source_type,
    const std::string& message) {

  return alarm_manager_->raise_alarm(
    source_id,
    source_type,
    models::AlarmSeverity::CRITICAL,
    message
  );
}

common::Result<std::shared_ptr<models::Alarm>> AlarmService::raise_warning(
    const common::UUID& source_id,
    const std::string& message) {

  return alarm_manager_->raise_alarm(
    source_id,
    models::AlarmSourceType::SENSOR,
    models::AlarmSeverity::WARNING,
    message
  );
}

common::Result<void> AlarmService::acknowledge_alarm(
    const common::UUID& alarm_id,
    const std::string& by) {

  return alarm_manager_->acknowledge_alarm(alarm_id, by);
}

common::Result<void> AlarmService::clear_alarm(const common::UUID& alarm_id) {
  return alarm_manager_->clear_alarm(alarm_id);
}

common::Result<std::vector<std::shared_ptr<models::Alarm>>>
AlarmService::get_active_alarms() const {

  return alarm_manager_->get_active_alarms();
}

common::Result<std::vector<std::shared_ptr<models::Alarm>>>
AlarmService::get_critical_alarms() const {

  return alarm_manager_->get_alarms_by_severity(models::AlarmSeverity::CRITICAL);
}

common::Result<std::vector<std::shared_ptr<models::Alarm>>>
AlarmService::get_alarm_history(
    const std::chrono::system_clock::time_point& from,
    const std::chrono::system_clock::time_point& to,
    int limit) const {

  return alarm_manager_->get_alarm_history(from, to);
}

common::Result<int> AlarmService::get_active_alarm_count() const {
  auto result = alarm_manager_->get_active_alarms();
  if (!result.is_ok()) {
    return common::Error(result.error().code(), result.error().message());
  }
  return static_cast<int>(result.value().size());
}

} // namespace services
