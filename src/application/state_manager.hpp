#pragma once

#include "../common/result.hpp"
#include "../models/system_state.hpp"
#include <memory>
#include <chrono>
#include <unordered_map>

namespace application {

class StateManager {
 public:
  StateManager();
  ~StateManager();

  common::Result<std::shared_ptr<models::SystemState>> get_current_state();

  common::Result<void> update_cpu_percent(double cpu_percent);
  common::Result<void> update_memory_mb(int memory_mb);
  common::Result<void> update_disk_percent(double disk_percent);

  common::Result<void> record_event_queue_depth(int depth, int max_depth);
  common::Result<void> record_dropped_event(int count);

  common::Result<void> record_heartbeat(const std::string& component);
  common::Result<void> check_heartbeats(int timeout_ms);

  common::Result<bool> is_resource_warning(double cpu_pct, int memory_mb,
                                            double disk_pct);

 private:
  std::shared_ptr<models::SystemState> current_state_;
  std::unordered_map<std::string, std::chrono::system_clock::time_point>
      component_heartbeats_;
  mutable std::mutex state_lock_;

  int resource_warning_cpu_ = 70;
  int resource_warning_memory_ = 60;
  int resource_warning_disk_ = 100;
};

}  // namespace application
