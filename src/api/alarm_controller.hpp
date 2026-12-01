#pragma once

#include "../common/uuid.hpp"
#include "../models/alarm.hpp"
#include "../services/alarm_service.hpp"
#include "response.hpp"
#include <memory>
#include <string>
#include <vector>

namespace api {

class AlarmController {
public:
  explicit AlarmController(std::shared_ptr<services::AlarmService> alarm_service);

  // GET /api/v1/alarms - List active alarms
  ApiResponse<std::string> get_active_alarms() const;

  // GET /api/v1/alarms/critical - Get critical alarms only
  ApiResponse<std::string> get_critical_alarms() const;

  // GET /api/v1/alarms/{id} - Get single alarm
  ApiResponse<std::string> get_alarm(const std::string& alarm_id) const;

  // POST /api/v1/alarms/{id}/acknowledge - Acknowledge alarm
  ApiResponse<void> acknowledge_alarm(
    const std::string& alarm_id,
    const std::string& by = "user") const;

  // POST /api/v1/alarms/{id}/clear - Clear alarm
  ApiResponse<void> clear_alarm(const std::string& alarm_id) const;

  // GET /api/v1/alarms/count - Get active alarm count
  ApiResponse<std::string> get_alarm_count() const;

private:
  std::shared_ptr<services::AlarmService> alarm_service_;

  static std::string alarm_to_json_string(const std::shared_ptr<models::Alarm>& alarm);
};

} // namespace api
