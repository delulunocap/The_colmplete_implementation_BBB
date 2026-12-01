#pragma once

#include "../application/read_model.hpp"
#include "response.hpp"
#include <memory>
#include <string>

namespace api {

class StateController {
public:
  explicit StateController(
    std::shared_ptr<application::ReadModel> read_model);

  // GET /api/v1/state/changes?since=N - Get changes since version N
  ApiResponse<std::string> get_changes(int since_version) const;

  // GET /api/v1/state/snapshot - Get full snapshot
  ApiResponse<std::string> get_snapshot() const;

  // GET /api/v1/state/version - Get current version
  ApiResponse<std::string> get_version() const;

private:
  std::shared_ptr<application::ReadModel> read_model_;
};

} // namespace api
