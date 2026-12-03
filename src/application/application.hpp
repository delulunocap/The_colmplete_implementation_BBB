#pragma once

#include "../common/result.hpp"
#include "app_state.hpp"
#include "state_manager.hpp"
#include "read_model.hpp"
#include "thread_pool.hpp"
#include <memory>
#include <atomic>

namespace application {

class Application {
 public:
  Application();
  ~Application();

  common::Result<void> startup();
  common::Result<void> shutdown();

  common::Result<void> run();
  void request_shutdown();

  AppState current_state() const;
  std::shared_ptr<models::SystemState> get_system_state();
  std::shared_ptr<ReadModel> get_read_model();

  bool is_running() const;
  bool is_shutting_down() const;

 private:
  std::unique_ptr<AppStateManager> state_manager_;
  std::unique_ptr<StateManager> sys_state_manager_;
  std::shared_ptr<ReadModel> read_model_;
  std::unique_ptr<ThreadPool> thread_pool_;

  std::atomic<bool> shutdown_requested_{false};

  common::Result<void> load_configuration();
  common::Result<void> initialize_database();
  common::Result<void> start_worker_threads();
  common::Result<void> wait_for_shutdown_signal();
  common::Result<void> cleanup();

  static void signal_handler(int signal);
};

}  // namespace application
