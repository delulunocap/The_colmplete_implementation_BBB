#pragma once

#include <queue>
#include <mutex>
#include <condition_variable>
#include <optional>
#include <memory>
#include <chrono>
#include "thread_utils.hpp"

namespace common {

// Priority level for events
enum class EventPriority {
  LOW = 0,
  NORMAL = 1,
  HIGH = 2,
  CRITICAL = 3
};

// Overflow strategy when queue is full
enum class OverflowStrategy {
  BLOCK,                  // Block until space available
  DROP_OLDEST,            // Drop oldest non-critical event
  DROP_OLDEST_NON_CRIT,   // Drop oldest low/normal priority
  DROP_CURRENT            // Drop the new event
};

// Generic thread-safe queue
template <typename T>
class ThreadSafeQueue {
public:
  explicit ThreadSafeQueue(size_t capacity = 1000)
      : capacity_(capacity), closed_(false) {}

  // Try to push with timeout
  bool push(const T& item, std::chrono::milliseconds timeout = std::chrono::milliseconds(-1)) {
    Lock lock(mutex_);

    if (timeout.count() < 0) {
      // No timeout: wait indefinitely
      cv_not_full_.wait(lock, [this] { return queue_.size() < capacity_ || closed_; });
    } else {
      // With timeout
      if (!cv_not_full_.wait_for(lock, timeout, [this] {
            return queue_.size() < capacity_ || closed_;
          })) {
        return false; // Timeout
      }
    }

    if (closed_) {
      return false;
    }

    queue_.push(item);
    cv_not_empty_.notify_one();
    return true;
  }

  // Try to pop with timeout
  std::optional<T> pop(std::chrono::milliseconds timeout = std::chrono::milliseconds(-1)) {
    Lock lock(mutex_);

    if (timeout.count() < 0) {
      // No timeout: wait indefinitely
      cv_not_empty_.wait(lock, [this] { return !queue_.empty() || closed_; });
    } else {
      // With timeout
      if (!cv_not_empty_.wait_for(lock, timeout, [this] {
            return !queue_.empty() || closed_;
          })) {
        return std::nullopt; // Timeout
      }
    }

    if (queue_.empty()) {
      return std::nullopt;
    }

    T item = queue_.front();
    queue_.pop();
    cv_not_full_.notify_one();
    return item;
  }

  // Non-blocking push
  bool try_push(const T& item) {
    Lock lock(mutex_);
    if (queue_.size() >= capacity_) {
      return false;
    }
    queue_.push(item);
    cv_not_empty_.notify_one();
    return true;
  }

  // Non-blocking pop
  std::optional<T> try_pop() {
    Lock lock(mutex_);
    if (queue_.empty()) {
      return std::nullopt;
    }
    T item = queue_.front();
    queue_.pop();
    cv_not_full_.notify_one();
    return item;
  }

  size_t size() const {
    Lock lock(mutex_);
    return queue_.size();
  }

  bool empty() const {
    Lock lock(mutex_);
    return queue_.empty();
  }

  size_t capacity() const {
    Lock lock(mutex_);
    return capacity_;
  }

  void close() {
    Lock lock(mutex_);
    closed_ = true;
    cv_not_empty_.notify_all();
    cv_not_full_.notify_all();
  }

  bool is_closed() const {
    Lock lock(mutex_);
    return closed_;
  }

  void clear() {
    Lock lock(mutex_);
    while (!queue_.empty()) {
      queue_.pop();
    }
    cv_not_full_.notify_all();
  }

protected:
  mutable std::mutex mutex_;
  std::condition_variable cv_not_empty_;
  std::condition_variable cv_not_full_;
  std::queue<T> queue_;
  size_t capacity_;
  bool closed_;
};

// Priority queue for events with overflow handling
template <typename T>
class PriorityQueue {
public:
  explicit PriorityQueue(size_t capacity = 10000,
                         OverflowStrategy strategy = OverflowStrategy::DROP_OLDEST_NON_CRIT)
      : capacity_(capacity), strategy_(strategy), closed_(false), dropped_count_(0) {}

  // Push with priority (requires T to have priority() method)
  bool push(const T& item) {
    Lock lock(mutex_);

    // If full, apply overflow strategy
    if (queue_.size() >= capacity_) {
      if (!handle_overflow(lock)) {
        return false;
      }
    }

    queue_.push(item);
    cv_not_empty_.notify_one();
    return true;
  }

  std::optional<T> pop(std::chrono::milliseconds timeout = std::chrono::milliseconds(-1)) {
    Lock lock(mutex_);

    if (timeout.count() < 0) {
      cv_not_empty_.wait(lock, [this] { return !queue_.empty() || closed_; });
    } else {
      if (!cv_not_empty_.wait_for(lock, timeout, [this] {
            return !queue_.empty() || closed_;
          })) {
        return std::nullopt;
      }
    }

    if (queue_.empty()) {
      return std::nullopt;
    }

    T item = queue_.front();
    queue_.pop();
    cv_not_full_.notify_one();
    return item;
  }

  size_t size() const {
    Lock lock(mutex_);
    return queue_.size();
  }

  size_t dropped_count() const {
    Lock lock(mutex_);
    return dropped_count_;
  }

  void close() {
    Lock lock(mutex_);
    closed_ = true;
    cv_not_empty_.notify_all();
  }

private:
  bool handle_overflow(Lock& lock) {
    switch (strategy_) {
      case OverflowStrategy::BLOCK:
        // Wait for space
        cv_not_full_.wait(lock, [this] { return queue_.size() < capacity_; });
        return true;

      case OverflowStrategy::DROP_CURRENT:
        dropped_count_++;
        return false;

      case OverflowStrategy::DROP_OLDEST:
      case OverflowStrategy::DROP_OLDEST_NON_CRIT: {
        // Find oldest non-critical event to drop
        // This is a simplified version - real implementation would need
        // priority tracking in the priority_queue
        if (!queue_.empty()) {
          queue_.pop();
          dropped_count_++;
          return true;
        }
        return false;
      }

      default:
        return false;
    }
  }

  mutable std::mutex mutex_;
  std::condition_variable cv_not_empty_;
  std::condition_variable cv_not_full_;
  std::priority_queue<T> queue_;
  size_t capacity_;
  OverflowStrategy strategy_;
  bool closed_;
  size_t dropped_count_;
};

// Simple bounded FIFO queue (like std::queue with size limit)
template <typename T>
class BoundedQueue : public ThreadSafeQueue<T> {
public:
  explicit BoundedQueue(size_t capacity = 1000) : ThreadSafeQueue<T>(capacity) {}

  // Fill percentage
  double fill_percent() const {
    Lock lock(this->mutex_);
    return (double)this->queue_.size() / this->capacity_ * 100.0;
  }

  // Check if queue is critical (>80% full)
  bool is_critical() const {
    Lock lock(this->mutex_);
    return this->queue_.size() > (this->capacity_ * 4 / 5);
  }

  // Reserve space for critical events (20% by default)
  bool push_with_reserve(const T& item, double reserve_percent = 0.2) {
    Lock lock(this->mutex_);
    size_t reserved = static_cast<size_t>(this->capacity_ * reserve_percent);
    size_t available = this->capacity_ - reserved;

    if (this->queue_.size() >= available) {
      return false;
    }

    this->queue_.push(item);
    this->cv_not_empty_.notify_one();
    return true;
  }
};

} // namespace common
