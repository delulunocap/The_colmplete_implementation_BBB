#include "state_controller.hpp"
#include <sstream>

namespace api {

StateController::StateController(
    std::shared_ptr<application::ReadModel> read_model)
    : read_model_(read_model) {
}

ApiResponse<std::string> StateController::get_changes(int since_version) const {
  if (!read_model_) {
    return ApiResponse<std::string>::error_response(500, "ReadModel not initialized");
  }

  auto result = read_model_->get_changes_since(since_version);
  if (!result.is_ok()) {
    return ApiResponse<std::string>::error_response(500, result.error().message());
  }

  std::stringstream ss;
  ss << "{"
     << "\"changes\":[";

  bool first = true;
  for (const auto& change : *result) {
    if (!first) ss << ",";

    ss << "{"
       << "\"version\":" << change.version << ","
       << "\"entity_type\":\"" << change.entity_type << "\","
       << "\"entity_id\":\"" << change.entity_id.to_string() << "\","
       << "\"change_type\":\"" << change.change_type << "\","
       << "\"data\":" << change.data
       << "}";
    first = false;
  }

  ss << "],"
     << "\"newVersion\":" << read_model_->get_current_version()
     << "}";

  return ApiResponse<std::string>::ok(ss.str());
}

ApiResponse<std::string> StateController::get_snapshot() const {
  if (!read_model_) {
    return ApiResponse<std::string>::error_response(500, "ReadModel not initialized");
  }

  auto result = read_model_->get_snapshot();
  if (!result.is_ok()) {
    return ApiResponse<std::string>::error_response(500, result.error().message());
  }

  return ApiResponse<std::string>::ok(*result);
}

ApiResponse<std::string> StateController::get_version() const {
  if (!read_model_) {
    return ApiResponse<std::string>::error_response(500, "ReadModel not initialized");
  }

  std::stringstream ss;
  ss << "{ \"version\": " << read_model_->get_current_version() << " }";

  return ApiResponse<std::string>::ok(ss.str());
}

} // namespace api
