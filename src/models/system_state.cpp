#include "system_state.hpp"

namespace models {

SystemState::SystemState()
    : cpu_percent_(0.0),
      memory_mb_(0),
      disk_percent_(0.0),
      uptime_seconds_(0),
      measured_at_(std::chrono::system_clock::now()) {
}

SystemState::SystemState(
    double cpu_percent,
    int memory_mb,
    double disk_percent,
    int uptime_seconds)
    : cpu_percent_(cpu_percent),
      memory_mb_(memory_mb),
      disk_percent_(disk_percent),
      uptime_seconds_(uptime_seconds),
      measured_at_(std::chrono::system_clock::now()) {
}

} // namespace models
