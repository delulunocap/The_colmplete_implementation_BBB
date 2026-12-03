#pragma once

#include "../common/result.hpp"
#include "../common/logger.hpp"
#include <string>
#include <vector>

namespace application {

enum class AppState {
  INITIALIZING = 0,
  LOADING_CONFIG = 1,
  STARTING = 2,
  READY = 3,
  RUNNING = 4,
  WARNING = 5,
  DEGRADED = 6,
  FAULT = 7,
};

class AppStateManager {
 public:
  AppStateManager();

  common::Result<void> transition(AppState next_state);
  AppState current_state() const;
  std::string state_to_string(AppState state) const;

  common::Result<void> mark_ready();
  common::Result<void> mark_running();
  common::Result<void> mark_warning(const std::string& reason);
  common::Result<void> mark_degraded(const std::string& reason);
  common::Result<void> mark_fault(const std::string& reason);

  bool is_ready() const;
  bool is_running() const;
  bool is_error_state() const;

 private:
  AppState current_state_;
  std::string status_reason_;
  mutable std::mutex state_lock_;

  bool is_valid_transition(AppState from, AppState to) const;
};

}  // namespace application
