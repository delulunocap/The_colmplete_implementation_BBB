#include "event.hpp"

namespace models {

Event::Event(
    const common::UUID& id,
    const std::string& event_type,
    const std::string& message,
    const std::chrono::system_clock::time_point& timestamp)
    : id_(id), event_type_(event_type), message_(message), timestamp_(timestamp) {
}

} // namespace models
