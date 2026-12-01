#pragma once

#include <functional>
#include <vector>
#include <memory>
#include <queue>
#include <mutex>
#include <condition_variable>
#include <typeinfo>
#include <typeindex>
#include <map>
#include <any>
#include <string>
#include <chrono>

namespace common {

class EventBus {
public:
  static constexpr size_t MAX_QUEUE_SIZE = 10000;

  EventBus();
  ~EventBus();

  template <typename EventType>
  void subscribe(std::function<void(const EventType&)> handler) {
    std::lock_guard<std::mutex> lock(handlers_mutex_);
    auto type_id = std::type_index(typeid(EventType));

    if (handlers_.find(type_id) == handlers_.end()) {
      handlers_[type_id] = std::vector<std::any>();
    }

    handlers_[type_id].push_back(handler);
  }

  template <typename EventType>
  void publish(const EventType& event, bool is_critical = false) {
    std::lock_guard<std::mutex> lock(queue_mutex_);

    // If queue is full and event is not critical, drop oldest non-critical
    if (event_queue_.size() >= MAX_QUEUE_SIZE) {
      if (is_critical) {
        // Drop oldest non-critical event
        while (!event_queue_.empty() && event_queue_.front().is_critical) {
          event_queue_.pop();
          if (event_queue_.size() < MAX_QUEUE_SIZE) break;
        }
        if (event_queue_.size() >= MAX_QUEUE_SIZE) {
          dropped_count_++;
          return;
        }
      } else {
        dropped_count_++;
        return;
      }
    }

    EventWrapper wrapper;
    wrapper.type_id = std::type_index(typeid(EventType));
    wrapper.event = std::make_any<EventType>(event);
    wrapper.is_critical = is_critical;
    wrapper.timestamp = std::chrono::system_clock::now();

    event_queue_.push(wrapper);
    queue_depth_++;
    cv_.notify_one();
  }

  void process_events();

  size_t queue_depth() const { return queue_depth_; }
  size_t dropped_count() const { return dropped_count_; }
  size_t max_queue_size() const { return MAX_QUEUE_SIZE; }

private:
  struct EventWrapper {
    std::type_index type_id = std::type_index(typeid(void));
    std::any event;
    bool is_critical = false;
    std::chrono::system_clock::time_point timestamp;
  };

  std::queue<EventWrapper> event_queue_;
  std::map<std::type_index, std::vector<std::any>> handlers_;

  mutable std::mutex queue_mutex_;
  mutable std::mutex handlers_mutex_;
  std::condition_variable cv_;

  size_t queue_depth_ = 0;
  size_t dropped_count_ = 0;

  template <typename EventType>
  void dispatch_event(const EventType& event) {
    std::lock_guard<std::mutex> lock(handlers_mutex_);
    auto type_id = std::type_index(typeid(EventType));

    if (handlers_.find(type_id) != handlers_.end()) {
      for (auto& handler_any : handlers_[type_id]) {
        try {
          auto handler = std::any_cast<std::function<void(const EventType&)>>(handler_any);
          handler(event);
        } catch (const std::bad_any_cast&) {
          // Handler type mismatch, skip
        }
      }
    }
  }

  friend class EventProcessor;
};

} // namespace common
