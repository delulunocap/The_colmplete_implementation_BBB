#pragma once

#include <thread>
#include <mutex>
#include <condition_variable>
#include <queue>
#include <optional>
#include <chrono>
#include <memory>

namespace common {

// Thread-safe ID wrapper
using ThreadId = std::thread::id;

inline ThreadId current_thread_id() {
  return std::this_thread::get_id();
}

// RAII lock guard (already in std, but explicit for clarity)
using Lock = std::unique_lock<std::mutex>;

// Synchronization primitive: simple thread-safe flag
class AtomicFlag {
public:
  AtomicFlag() : flag_(false) {}

  void set() {
    Lock lock(mutex_);
    flag_ = true;
    cv_.notify_all();
  }

  void clear() {
    Lock lock(mutex_);
    flag_ = false;
  }

  bool is_set() const {
    Lock lock(mutex_);
    return flag_;
  }

  void wait_until_set(std::chrono::milliseconds timeout = std::chrono::milliseconds(-1)) {
    Lock lock(mutex_);
    if (timeout.count() < 0) {
      cv_.wait(lock, [this] { return flag_; });
    } else {
      cv_.wait_for(lock, timeout, [this] { return flag_; });
    }
  }

private:
  mutable std::mutex mutex_;
  std::condition_variable cv_;
  bool flag_;
};

// Thread-safe wrapper for a single value
template <typename T>
class ThreadSafeValue {
public:
  ThreadSafeValue() = default;
  explicit ThreadSafeValue(const T& initial) : value_(initial) {}

  T get() const {
    Lock lock(mutex_);
    return value_;
  }

  void set(const T& val) {
    Lock lock(mutex_);
    value_ = val;
    cv_.notify_all();
  }

  void set(T&& val) {
    Lock lock(mutex_);
    value_ = std::move(val);
    cv_.notify_all();
  }

  bool wait_for(const T& expected, std::chrono::milliseconds timeout) {
    Lock lock(mutex_);
    return cv_.wait_for(lock, timeout, [this, &expected] {
      return value_ == expected;
    });
  }

private:
  mutable std::mutex mutex_;
  std::condition_variable cv_;
  T value_;
};

// Scoped thread name for debugging (platform-independent stub)
class ScopedThreadName {
public:
  explicit ScopedThreadName(const std::string& name) : name_(name) {
    // On Linux: pthread_setname_np(pthread_self(), name.c_str());
    // On Windows: SetThreadDescription(GetCurrentThread(), ...);
    // For now, just store it
  }

  ~ScopedThreadName() = default;

  const std::string& name() const { return name_; }

private:
  std::string name_;
};

// Notify object: signals completion
class Notification {
public:
  Notification() : notified_(false) {}

  void notify() {
    Lock lock(mutex_);
    notified_ = true;
    cv_.notify_all();
  }

  bool is_notified() const {
    Lock lock(mutex_);
    return notified_;
  }

  void wait(std::chrono::milliseconds timeout = std::chrono::milliseconds(-1)) {
    Lock lock(mutex_);
    if (timeout.count() < 0) {
      cv_.wait(lock, [this] { return notified_; });
    } else {
      cv_.wait_for(lock, timeout, [this] { return notified_; });
    }
  }

  void reset() {
    Lock lock(mutex_);
    notified_ = false;
  }

private:
  mutable std::mutex mutex_;
  std::condition_variable cv_;
  bool notified_;
};

} // namespace common
