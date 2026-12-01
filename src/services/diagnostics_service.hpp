#pragma once

#include "../common/result.hpp"
#include <memory>
#include <chrono>
#include <set>
#include <string>

namespace services {

class DiagnosticsService {
public:
  struct SystemMetrics {
    float cpu_percent = 0.0f;           // 0-100%
    int memory_mb = 0;                  // MB used
    float disk_percent = 0.0f;          // 0-100%
    int uptime_seconds = 0;             // seconds since startup
    int event_queue_depth = 0;          // current queue size
    int event_queue_max = 10000;        // max capacity
    int event_queue_dropped = 0;        // dropped events
    std::string system_state = "ready"; // initializing|running|warning|degraded|fault
  };

  DiagnosticsService();
  ~DiagnosticsService();

  // Get current system metrics
  common::Result<SystemMetrics> get_metrics() const;

  // Get system state
  common::Result<std::string> get_system_state() const;

  // Update metrics (called by monitoring threads)
  common::Result<void> update_cpu_usage(float percent);
  common::Result<void> update_memory_usage(int mb);
  common::Result<void> update_disk_usage(float percent);
  common::Result<void> update_queue_state(int depth, int dropped);

  // Health checks
  common::Result<bool> is_healthy() const;
  common::Result<bool> is_cpu_healthy() const;
  common::Result<bool> is_memory_healthy() const;
  common::Result<bool> is_disk_healthy() const;

  // State transitions
  common::Result<void> transition_to_state(const std::string& new_state);

  // Uptime tracking
  common::Result<int> get_uptime_seconds() const;

private:
  SystemMetrics metrics_;
  std::chrono::system_clock::time_point startup_time_;

  static constexpr float CPU_WARNING_THRESHOLD = 80.0f;    // 80%
  static constexpr float CPU_CRITICAL_THRESHOLD = 95.0f;   // 95%
  static constexpr int MEMORY_WARNING_THRESHOLD = 400;     // 400 MB
  static constexpr int MEMORY_CRITICAL_THRESHOLD = 450;    // 450 MB
  static constexpr float DISK_WARNING_THRESHOLD = 80.0f;   // 80%
  static constexpr float DISK_CRITICAL_THRESHOLD = 95.0f;  // 95%
};

} // namespace services
