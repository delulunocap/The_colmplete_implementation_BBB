#include "diagnostics_service.hpp"

namespace services {

DiagnosticsService::DiagnosticsService()
    : startup_time_(std::chrono::system_clock::now()) {
  metrics_.system_state = "initializing";
}

DiagnosticsService::~DiagnosticsService() {}

common::Result<DiagnosticsService::SystemMetrics> DiagnosticsService::get_metrics() const {
  // Update uptime
  auto now = std::chrono::system_clock::now();
  auto duration = std::chrono::duration_cast<std::chrono::seconds>(now - startup_time_);

  SystemMetrics current_metrics = metrics_;
  current_metrics.uptime_seconds = static_cast<int>(duration.count());

  return current_metrics;
}

common::Result<std::string> DiagnosticsService::get_system_state() const {
  return metrics_.system_state;
}

common::Result<void> DiagnosticsService::update_cpu_usage(float percent) {
  if (percent < 0.0f || percent > 100.0f) {
    return common::Error(common::ErrorCode::INVALID_ARGUMENT, "CPU percent must be 0-100");
  }
  metrics_.cpu_percent = percent;
  return common::Result<void>();
}

common::Result<void> DiagnosticsService::update_memory_usage(int mb) {
  if (mb < 0) {
    return common::Error(common::ErrorCode::INVALID_ARGUMENT, "Memory MB must be >= 0");
  }
  metrics_.memory_mb = mb;
  return common::Result<void>();
}

common::Result<void> DiagnosticsService::update_disk_usage(float percent) {
  if (percent < 0.0f || percent > 100.0f) {
    return common::Error(common::ErrorCode::INVALID_ARGUMENT, "Disk percent must be 0-100");
  }
  metrics_.disk_percent = percent;
  return common::Result<void>();
}

common::Result<void> DiagnosticsService::update_queue_state(int depth, int dropped) {
  if (depth < 0 || dropped < 0) {
    return common::Error(common::ErrorCode::INVALID_ARGUMENT, "Queue metrics must be >= 0");
  }
  metrics_.event_queue_depth = depth;
  metrics_.event_queue_dropped = dropped;
  return common::Result<void>();
}

common::Result<bool> DiagnosticsService::is_healthy() const {
  return is_cpu_healthy().is_ok() &&
         is_memory_healthy().is_ok() &&
         is_disk_healthy().is_ok();
}

common::Result<bool> DiagnosticsService::is_cpu_healthy() const {
  if (metrics_.cpu_percent >= CPU_CRITICAL_THRESHOLD) {
    return common::Error(common::ErrorCode::INTERNAL_ERROR, "CPU critical");
  }
  if (metrics_.cpu_percent >= CPU_WARNING_THRESHOLD) {
    return common::Error(common::ErrorCode::INTERNAL_ERROR, "CPU warning");
  }
  return true;
}

common::Result<bool> DiagnosticsService::is_memory_healthy() const {
  if (metrics_.memory_mb >= MEMORY_CRITICAL_THRESHOLD) {
    return common::Error(common::ErrorCode::INTERNAL_ERROR, "Memory critical");
  }
  if (metrics_.memory_mb >= MEMORY_WARNING_THRESHOLD) {
    return common::Error(common::ErrorCode::INTERNAL_ERROR, "Memory warning");
  }
  return true;
}

common::Result<bool> DiagnosticsService::is_disk_healthy() const {
  if (metrics_.disk_percent >= DISK_CRITICAL_THRESHOLD) {
    return common::Error(common::ErrorCode::INTERNAL_ERROR, "Disk critical");
  }
  if (metrics_.disk_percent >= DISK_WARNING_THRESHOLD) {
    return common::Error(common::ErrorCode::INTERNAL_ERROR, "Disk warning");
  }
  return true;
}

common::Result<void> DiagnosticsService::transition_to_state(
    const std::string& new_state) {

  if (new_state.empty()) {
    return common::Error(common::ErrorCode::INVALID_ARGUMENT, "State cannot be empty");
  }

  // Validate state transitions
  static const std::set<std::string> VALID_STATES = {
    "initializing", "loading_config", "starting", "ready",
    "running", "warning", "degraded", "fault"
  };

  if (VALID_STATES.find(new_state) == VALID_STATES.end()) {
    return common::Error(common::ErrorCode::INVALID_ARGUMENT,
                        "Invalid state: " + new_state);
  }

  metrics_.system_state = new_state;
  return common::Result<void>();
}

common::Result<int> DiagnosticsService::get_uptime_seconds() const {
  auto now = std::chrono::system_clock::now();
  auto duration = std::chrono::duration_cast<std::chrono::seconds>(now - startup_time_);
  return static_cast<int>(duration.count());
}

} // namespace services
