#pragma once

#include "../common/uuid.hpp"
#include <string>
#include <chrono>

namespace models {

enum class AlarmSourceType {
  SENSOR,
  OUTPUT,
  SYSTEM,
  COMMUNICATION,
  RESOURCE
};

enum class AlarmSeverity {
  CRITICAL,
  WARNING,
  INFO
};

enum class AlarmState {
  ACTIVE,
  ACKNOWLEDGED,
  CLEARED
};

class Alarm {
public:
  Alarm(
    const common::UUID& id,
    const common::UUID& source_id,
    AlarmSourceType source_type,
    AlarmSeverity severity,
    AlarmState state,
    const std::string& message
  );

  const common::UUID& id() const { return id_; }
  const common::UUID& source_id() const { return source_id_; }
  AlarmSourceType source_type() const { return source_type_; }
  AlarmSeverity severity() const { return severity_; }
  AlarmState state() const { return state_; }
  const std::string& message() const { return message_; }
  const std::chrono::system_clock::time_point& raised_at() const { return raised_at_; }
  const std::chrono::system_clock::time_point& acknowledged_at() const { return acknowledged_at_; }
  const std::chrono::system_clock::time_point& cleared_at() const { return cleared_at_; }

  void acknowledge(const std::string& by = "");
  void clear();

private:
  common::UUID id_;
  common::UUID source_id_;
  AlarmSourceType source_type_;
  AlarmSeverity severity_;
  AlarmState state_;
  std::string message_;
  std::chrono::system_clock::time_point raised_at_;
  std::chrono::system_clock::time_point acknowledged_at_;
  std::chrono::system_clock::time_point cleared_at_;
  std::string acknowledged_by_;
};

} // namespace models
