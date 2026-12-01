#include "read_model.hpp"

namespace application {

ReadModel::ReadModel() {
}

ReadModel::~ReadModel() {
}

int ReadModel::get_current_version() const {
  return current_version_;
}

void ReadModel::increment_version() {
  current_version_++;
}

void ReadModel::record_change(const StateChange& change) {
  change_log_.push_back(change);

  // Keep only the last MAX_CHANGES
  if (change_log_.size() > MAX_CHANGES) {
    change_log_.erase(change_log_.begin());
  }
}

common::Result<std::vector<StateChange>> ReadModel::get_changes_since(
    int since_version) const {

  std::vector<StateChange> result;

  for (const auto& change : change_log_) {
    if (change.version > since_version) {
      result.push_back(change);
    }
  }

  return result;
}

common::Result<std::string> ReadModel::get_snapshot() const {
  // In a real implementation, this would construct a full snapshot JSON
  // from the current state of all entities
  std::string snapshot = "{\"version\":" + std::to_string(current_version_) + ","
                        "\"entities\":{\"sensors\":[],\"alarms\":[],\"outputs\":[]}}";
  return snapshot;
}

int ReadModel::get_total_changes() const {
  return change_log_.size();
}

} // namespace application
