#pragma once

#include "../common/result.hpp"
#include "../models/alarm.hpp"
#include "response.hpp"
#include <memory>
#include <vector>

namespace api {

class AlarmController {
 public:
  struct GetAlarmsResponse {
    std::vector<std::shared_ptr<models::Alarm>> alarms;
    PaginatedResponse pagination;
  };

  ApiResponse<GetAlarmsResponse> get_active_alarms(int page = 1, int page_size = 100);
  ApiResponse<GetAlarmsResponse> get_recent_alarms(int limit = 100);
  ApiResponse<std::shared_ptr<models::Alarm>> get_alarm(const std::string& alarm_id);
  ApiResponse<void> acknowledge_alarm(const std::string& alarm_id, const std::string& user);
  ApiResponse<void> clear_alarm(const std::string& alarm_id);
};

}  // namespace api
