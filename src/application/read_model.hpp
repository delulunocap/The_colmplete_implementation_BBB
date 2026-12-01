#pragma once

#include "../common/result.hpp"
#include "../common/uuid.hpp"
#include <memory>
#include <string>
#include <vector>
#include <chrono>

namespace application {

struct StateChange {
  int version;
  std::chrono::system_clock::time_point timestamp;
  std::string entity_type;      // "sensor", "alarm", "output", "diagnostic"
  common::UUID entity_id;
  std::string change_type;      // "created", "updated", "deleted", "state_changed"
  std::string data;             // JSON delta
};

class ReadModel {
public:
  ReadModel();
  ~ReadModel();

  // Versioning
  int get_current_version() const;
  void increment_version();

  // Track changes
  void record_change(const StateChange& change);

  // Query changes since a specific version
  common::Result<std::vector<StateChange>> get_changes_since(int since_version) const;

  // Get full snapshot at current version
  common::Result<std::string> get_snapshot() const;

  // Statistics
  int get_total_changes() const;

private:
  int current_version_ = 0;
  std::vector<StateChange> change_log_;

  static constexpr int MAX_CHANGES = 10000;  // Keep last 10K changes
};

} // namespace application
