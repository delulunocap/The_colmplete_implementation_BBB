#pragma once

#include "../common/result.hpp"
#include "../common/logger.hpp"
#include <thread>
#include <list>
#include <memory>
#include <functional>
#include <atomic>

namespace application {

enum class ThreadType {
  SENSOR = 0,
  DATABASE = 1,
  EVENT = 2,
  CONTROL = 3,
  ALARM = 4,
  API = 5,
  DISPLAY = 6,
};

using ThreadFunction = std::function<void()>;

class ThreadPool {
 public:
  ThreadPool();
  ~ThreadPool();

  common::Result<void> start_thread(ThreadType type, ThreadFunction fn);
  common::Result<void> stop_all_threads();
  common::Result<void> wait_for_all_threads();

  int active_thread_count() const;
  bool all_threads_running() const;

 private:
  struct WorkerThread {
    ThreadType type;
    std::unique_ptr<std::thread> thread;
    std::atomic<bool> running{false};

    WorkerThread() : type(ThreadType::SENSOR), running(false) {}
    WorkerThread(const WorkerThread&) = delete;
    WorkerThread& operator=(const WorkerThread&) = delete;
    WorkerThread(WorkerThread&& other) noexcept
        : type(other.type),
          thread(std::move(other.thread)),
          running(other.running.load()) {}
    WorkerThread& operator=(WorkerThread&& other) noexcept {
      if (this != &other) {
        type = other.type;
        thread = std::move(other.thread);
        running.store(other.running.load());
      }
      return *this;
    }
  };

  std::list<WorkerThread> workers_;
  mutable std::mutex pool_lock_;

  std::string thread_type_to_string(ThreadType type) const;
};

}  // namespace application
