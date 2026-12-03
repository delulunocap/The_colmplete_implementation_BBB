#pragma once

#include <chrono>
#include <string>

namespace models {

class SystemState {
 public:
  SystemState();
  SystemState(
    double cpu_percent,
    int memory_mb,
    double disk_percent,
    int uptime_seconds = 0
  );

  int uptime_seconds() const { return uptime_seconds_; }
  const std::chrono::system_clock::time_point& measured_at() const { return measured_at_; }

  std::string state;
  int event_queue_depth = 0;
  int event_queue_max_depth = 0;
  int event_queue_dropped_count = 0;
  double cpu_percent = 0.0;
  int memory_mb = 0;
  double disk_percent = 0.0;

 private:
  double cpu_percent_;
  int memory_mb_;
  double disk_percent_;
  int uptime_seconds_;
  std::chrono::system_clock::time_point measured_at_;
};

} // namespace models
