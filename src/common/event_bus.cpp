#include "event_bus.hpp"
namespace common {
EventBus::EventBus() : queue_depth_(0), dropped_count_(0) {}
EventBus::~EventBus() {}
void EventBus::process_events() {}
}
