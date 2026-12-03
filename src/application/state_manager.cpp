#include "state_manager.hpp"
#include "../common/logger.hpp"
#include <mutex>

namespace application {

StateManager::StateManager() {
  current_state_ = std::make_shared<models::SystemState>();
  current_state_->state = "initializing";
  current_state_->cpu_percent = 0.0;
  current_state_->memory_mb = 0;
  current_state_->disk_percent = 0.0;
  current_state_->event_queue_depth = 0;
  current_state_->event_queue_max_depth = 10000;
  current_state_->event_queue_dropped_count = 0;
  common::Logger::debug("StateManager initialized");
}

StateManager::~StateManager() {}

common::Result<std::shared_ptr<models::SystemState>>
StateManager::get_current_state() {
  std::lock_guard<std::mutex> lock(state_lock_);
  return current_state_;
}

common::Result<void> StateManager::update_cpu_percent(double cpu_percent) {
  std::lock_guard<std::mutex> lock(state_lock_);
  current_state_->cpu_percent = cpu_percent;
  common::Logger::debug("CPU updated: %.1f%%", cpu_percent);
  return common::Result<void>();
}

common::Result<void> StateManager::update_memory_mb(int memory_mb) {
  std::lock_guard<std::mutex> lock(state_lock_);
  current_state_->memory_mb = memory_mb;
  common::Logger::debug("Memory updated: %d MB", memory_mb);
  return common::Result<void>();
}

common::Result<void> StateManager::update_disk_percent(double disk_percent) {
  std::lock_guard<std::mutex> lock(state_lock_);
  current_state_->disk_percent = disk_percent;
  common::Logger::debug("Disk updated: %.1f%%", disk_percent);
  return common::Result<void>();
}

common::Result<void> StateManager::record_event_queue_depth(int depth,
                                                             int max_depth) {
  std::lock_guard<std::mutex> lock(state_lock_);
  current_state_->event_queue_depth = depth;
  current_state_->event_queue_max_depth = max_depth;
  common::Logger::debug("Event queue depth: %d/%d", depth, max_depth);
  return common::Result<void>();
}

common::Result<void> StateManager::record_dropped_event(int count) {
  std::lock_guard<std::mutex> lock(state_lock_);
  current_state_->event_queue_dropped_count += count;
  if (count > 0) {
    common::Logger::warn("Events dropped: %d (total: %d)", 
                         count, current_state_->event_queue_dropped_count);
  }
  return common::Result<void>();
}

common::Result<void> StateManager::record_heartbeat(
    const std::string& component) {
  std::lock_guard<std::mutex> lock(state_lock_);
  component_heartbeats_[component] = std::chrono::system_clock::now();
  common::Logger::trace("Heartbeat from: %s", component.c_str());
  return common::Result<void>();
}

common::Result<void> StateManager::check_heartbeats(int timeout_ms) {
  std::lock_guard<std::mutex> lock(state_lock_);
  auto now = std::chrono::system_clock::now();
  std::chrono::milliseconds timeout(timeout_ms);

  for (const auto& [component, last_heartbeat] : component_heartbeats_) {
    auto elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(
        now - last_heartbeat);
    if (elapsed > timeout) {
      common::Logger::warn("Component heartbeat timeout: %s (%.0f ms)",
                           component.c_str(),
                           static_cast<double>(elapsed.count()));
    }
  }
  return common::Result<void>();
}

common::Result<bool> StateManager::is_resource_warning(double cpu_pct,
                                                        int memory_mb,
                                                        double disk_pct) {
  bool warning = false;

  if (cpu_pct > resource_warning_cpu_) {
    common::Logger::warn("CPU usage high: %.1f%% (threshold: %d%%)", 
                         cpu_pct, resource_warning_cpu_);
    warning = true;
  }
  if (memory_mb > resource_warning_memory_) {
    common::Logger::warn("Memory usage high: %d MB (threshold: %d MB)",
                         memory_mb, resource_warning_memory_);
    warning = true;
  }
  if (disk_pct > resource_warning_disk_) {
    common::Logger::warn("Disk usage high: %.1f%% (threshold: %d%%)",
                         disk_pct, resource_warning_disk_);
    warning = true;
  }

  return warning;
}

}  // namespace application
