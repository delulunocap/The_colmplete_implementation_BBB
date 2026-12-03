#include "app_state.hpp"
#include <mutex>

namespace application {

AppStateManager::AppStateManager() : current_state_(AppState::INITIALIZING) {
  common::Logger::info("AppStateManager initialized in state: INITIALIZING");
}

common::Result<void> AppStateManager::transition(AppState next_state) {
  std::lock_guard<std::mutex> lock(state_lock_);

  if (!is_valid_transition(current_state_, next_state)) {
    return common::Error(common::ErrorCode::INVALID_STATE,
                         "Invalid state transition from " +
                             state_to_string(current_state_) + " to " +
                             state_to_string(next_state));
  }

  common::Logger::info("State transition: %s → %s",
                       state_to_string(current_state_).c_str(),
                       state_to_string(next_state).c_str());

  current_state_ = next_state;
  return common::Result<void>();
}

AppState AppStateManager::current_state() const {
  std::lock_guard<std::mutex> lock(state_lock_);
  return current_state_;
}

std::string AppStateManager::state_to_string(AppState state) const {
  switch (state) {
    case AppState::INITIALIZING:
      return "INITIALIZING";
    case AppState::LOADING_CONFIG:
      return "LOADING_CONFIG";
    case AppState::STARTING:
      return "STARTING";
    case AppState::READY:
      return "READY";
    case AppState::RUNNING:
      return "RUNNING";
    case AppState::WARNING:
      return "WARNING";
    case AppState::DEGRADED:
      return "DEGRADED";
    case AppState::FAULT:
      return "FAULT";
    default:
      return "UNKNOWN";
  }
}

common::Result<void> AppStateManager::mark_ready() {
  return transition(AppState::READY);
}

common::Result<void> AppStateManager::mark_running() {
  return transition(AppState::RUNNING);
}

common::Result<void> AppStateManager::mark_warning(
    const std::string& reason) {
  std::lock_guard<std::mutex> lock(state_lock_);
  status_reason_ = reason;
  current_state_ = AppState::WARNING;
  common::Logger::warn("System warning: %s", reason.c_str());
  return common::Result<void>();
}

common::Result<void> AppStateManager::mark_degraded(
    const std::string& reason) {
  std::lock_guard<std::mutex> lock(state_lock_);
  status_reason_ = reason;
  current_state_ = AppState::DEGRADED;
  common::Logger::warn("System degraded: %s", reason.c_str());
  return common::Result<void>();
}

common::Result<void> AppStateManager::mark_fault(const std::string& reason) {
  std::lock_guard<std::mutex> lock(state_lock_);
  status_reason_ = reason;
  current_state_ = AppState::FAULT;
  common::Logger::error("System fault: %s", reason.c_str());
  return common::Result<void>();
}

bool AppStateManager::is_ready() const {
  std::lock_guard<std::mutex> lock(state_lock_);
  return current_state_ == AppState::READY;
}

bool AppStateManager::is_running() const {
  std::lock_guard<std::mutex> lock(state_lock_);
  return current_state_ == AppState::RUNNING;
}

bool AppStateManager::is_error_state() const {
  std::lock_guard<std::mutex> lock(state_lock_);
  return current_state_ == AppState::WARNING || 
         current_state_ == AppState::DEGRADED || 
         current_state_ == AppState::FAULT;
}

bool AppStateManager::is_valid_transition(AppState from, AppState to) const {
  if (from == to) return true;

  // State machine transitions
  switch (from) {
    case AppState::INITIALIZING:
      return to == AppState::LOADING_CONFIG;
    case AppState::LOADING_CONFIG:
      return to == AppState::STARTING;
    case AppState::STARTING:
      return to == AppState::READY || to == AppState::FAULT;
    case AppState::READY:
      return to == AppState::RUNNING || to == AppState::WARNING;
    case AppState::RUNNING:
      return to == AppState::WARNING || to == AppState::DEGRADED ||
             to == AppState::FAULT;
    case AppState::WARNING:
      return to == AppState::RUNNING || to == AppState::DEGRADED ||
             to == AppState::FAULT;
    case AppState::DEGRADED:
      return to == AppState::RUNNING || to == AppState::WARNING ||
             to == AppState::FAULT;
    case AppState::FAULT:
      return false;
    default:
      return false;
  }
}

}  // namespace application
