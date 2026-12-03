#pragma once

#include "../common/uuid.hpp"
#include <string>
#include <chrono>

namespace models {

class Event {
public:
  Event(
    const common::UUID& id,
    const std::string& event_type,
    const std::string& message,
    const std::chrono::system_clock::time_point& timestamp = std::chrono::system_clock::now()
  );

  const common::UUID& id() const { return id_; }
  const std::string& event_type() const { return event_type_; }
  const std::string& message() const { return message_; }
  const std::chrono::system_clock::time_point& timestamp() const { return timestamp_; }

private:
  common::UUID id_;
  std::string event_type_;
  std::string message_;
  std::chrono::system_clock::time_point timestamp_;
};

} // namespace models
