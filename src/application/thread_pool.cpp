#include "thread_pool.hpp"
#include <chrono>

namespace application {

ThreadPool::ThreadPool() {
  common::Logger::info("ThreadPool initialized (capacity for 7 worker threads)");
}

ThreadPool::~ThreadPool() {
  stop_all_threads();
  wait_for_all_threads();
}

common::Result<void> ThreadPool::start_thread(ThreadType type,
                                               ThreadFunction fn) {
  if (!fn) {
    return common::Error(common::ErrorCode::INVALID_ARGUMENT,
                         "Thread function cannot be null");
  }

  std::lock_guard<std::mutex> lock(pool_lock_);

  WorkerThread worker;
  worker.type = type;
  worker.running = true;

  worker.thread = std::make_unique<std::thread>([this, fn, type]() {
    common::Logger::info("Thread started: %s", thread_type_to_string(type).c_str());
    try {
      fn();
    } catch (const std::exception& e) {
      common::Logger::error("Thread exception (%s): %s",
                            thread_type_to_string(type).c_str(), e.what());
    }
    common::Logger::info("Thread stopped: %s", thread_type_to_string(type).c_str());
  });

  workers_.push_back(std::move(worker));
  common::Logger::debug("Thread started: %s (total: %zu)",
                        thread_type_to_string(type).c_str(), workers_.size());

  return common::Result<void>();
}

common::Result<void> ThreadPool::stop_all_threads() {
  std::lock_guard<std::mutex> lock(pool_lock_);
  common::Logger::info("Stopping %zu worker threads", workers_.size());

  for (auto& worker : workers_) {
    worker.running = false;
  }

  return common::Result<void>();
}

common::Result<void> ThreadPool::wait_for_all_threads() {
  std::vector<std::thread*> threads_to_join;

  {
    std::lock_guard<std::mutex> lock(pool_lock_);
    for (auto& worker : workers_) {
      if (worker.thread && worker.thread->joinable()) {
        threads_to_join.push_back(worker.thread.get());
      }
    }
  }

  for (auto* thread : threads_to_join) {
    if (thread->joinable()) {
      thread->join();
    }
  }

  std::lock_guard<std::mutex> lock(pool_lock_);
  workers_.clear();
  common::Logger::info("All worker threads joined");

  return common::Result<void>();
}

int ThreadPool::active_thread_count() const {
  std::lock_guard<std::mutex> lock(pool_lock_);
  int count = 0;
  for (const auto& worker : workers_) {
    if (worker.running) count++;
  }
  return count;
}

bool ThreadPool::all_threads_running() const {
  std::lock_guard<std::mutex> lock(pool_lock_);
  if (workers_.empty()) return false;
  for (const auto& worker : workers_) {
    if (!worker.running) return false;
  }
  return true;
}

std::string ThreadPool::thread_type_to_string(ThreadType type) const {
  switch (type) {
    case ThreadType::SENSOR:
      return "SensorThread";
    case ThreadType::DATABASE:
      return "DatabaseThread";
    case ThreadType::EVENT:
      return "EventThread";
    case ThreadType::CONTROL:
      return "ControlThread";
    case ThreadType::ALARM:
      return "AlarmThread";
    case ThreadType::API:
      return "APIThread";
    case ThreadType::DISPLAY:
      return "DisplayThread";
    default:
      return "UnknownThread";
  }
}

}  // namespace application
