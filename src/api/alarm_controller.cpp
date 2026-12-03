#include "alarm_controller.hpp"
#include "../common/logger.hpp"

namespace api {

ApiResponse<AlarmController::GetAlarmsResponse> 
AlarmController::get_active_alarms(int page, int page_size) {
  common::Logger::debug("get_active_alarms: page %d, size %d", page, page_size);
  // TODO: Implement
  return ApiResponse<GetAlarmsResponse>::error_response(501, "Not implemented");
}

ApiResponse<AlarmController::GetAlarmsResponse> 
AlarmController::get_recent_alarms(int limit) {
  common::Logger::debug("get_recent_alarms: limit %d", limit);
  // TODO: Implement
  return ApiResponse<GetAlarmsResponse>::error_response(501, "Not implemented");
}

ApiResponse<std::shared_ptr<models::Alarm>> 
AlarmController::get_alarm(const std::string& alarm_id) {
  common::Logger::debug("get_alarm: %s", alarm_id.c_str());
  // TODO: Implement
  return ApiResponse<std::shared_ptr<models::Alarm>>::error_response(501, "Not implemented");
}

ApiResponse<void> 
AlarmController::acknowledge_alarm(const std::string& alarm_id, const std::string& user) {
  common::Logger::debug("acknowledge_alarm: %s by %s", alarm_id.c_str(), user.c_str());
  // TODO: Implement
  return ApiResponse<void>::error_response(501, "Not implemented");
}

ApiResponse<void> 
AlarmController::clear_alarm(const std::string& alarm_id) {
  common::Logger::debug("clear_alarm: %s", alarm_id.c_str());
  // TODO: Implement
  return ApiResponse<void>::error_response(501, "Not implemented");
}

}  // namespace api
