#include "application.hpp"
#include "../common/logger.hpp"
#include "../config/config_loader.hpp"
#include "../database/migrations.hpp"
#include <csignal>
#include <chrono>

namespace application {

static Application* g_app_instance = nullptr;

void Application::signal_handler(int signal) {
  if (g_app_instance) {
    common::Logger::warn("Signal received: %d", signal);
    g_app_instance->request_shutdown();
  }
}

Application::Application() {
  g_app_instance = this;
  state_manager_ = std::make_unique<AppStateManager>();
  sys_state_manager_ = std::make_unique<StateManager>();
  read_model_ = std::make_shared<ReadModel>();
  thread_pool_ = std::make_unique<ThreadPool>();
  common::Logger::info("Application instance created");
}

Application::~Application() {
  shutdown();
  g_app_instance = nullptr;
}

common::Result<void> Application::startup() {
  common::Logger::info("Application startup sequence starting");

  // State: INITIALIZING → LOADING_CONFIG
  auto state_result = state_manager_->transition(AppState::LOADING_CONFIG);
  if (!state_result.is_ok()) return state_result;

  // Load bootstrap configuration
  auto config_result = load_configuration();
  if (!config_result.is_ok()) {
    state_manager_->mark_fault("Configuration load failed");
    return config_result;
  }

  // State: LOADING_CONFIG → STARTING
  state_result = state_manager_->transition(AppState::STARTING);
  if (!state_result.is_ok()) return state_result;

  // Initialize database
  auto db_result = initialize_database();
  if (!db_result.is_ok()) {
    state_manager_->mark_fault("Database initialization failed");
    return db_result;
  }

  // Start worker threads
  auto threads_result = start_worker_threads();
  if (!threads_result.is_ok()) {
    state_manager_->mark_fault("Failed to start worker threads");
    return threads_result;
  }

  // State: STARTING → READY
  state_result = state_manager_->mark_ready();
  if (!state_result.is_ok()) return state_result;

  // State: READY → RUNNING
  state_result = state_manager_->mark_running();
  if (!state_result.is_ok()) return state_result;

  common::Logger::info("Application startup sequence completed successfully");
  return common::Result<void>();
}

common::Result<void> Application::load_configuration() {
  common::Logger::info("Loading bootstrap configuration");

  // TODO: Load from config file
  // config::ConfigLoader::load_from_file("/etc/monitoring-control/config.yaml")

  return common::Result<void>();
}

common::Result<void> Application::initialize_database() {
  common::Logger::info("Initializing database");

  // TODO: Run migrations
  // database::Migrations::apply()

  return common::Result<void>();
}

common::Result<void> Application::start_worker_threads() {
  common::Logger::info("Starting %d worker threads", 7);

  // TODO: Spawn 7 worker threads
  // - SensorThread: Poll sensors at configured intervals
  // - DatabaseThread: Single writer for atomic database updates
  // - EventThread: Process events and update ReadModel
  // - ControlThread: Execute output commands
  // - AlarmThread: Evaluate rules and raise alarms
  // - APIThread: REST API server
  // - DisplayThread: Local Qt display updates

  return common::Result<void>();
}

common::Result<void> Application::shutdown() {
  common::Logger::info("Application shutdown sequence starting");

  shutdown_requested_ = true;

  if (thread_pool_) {
    thread_pool_->stop_all_threads();
    thread_pool_->wait_for_all_threads();
  }

  auto cleanup_result = cleanup();

  common::Logger::info("Application shutdown sequence completed");
  return cleanup_result;
}

common::Result<void> Application::run() {
  common::Logger::info("Application entering main event loop");

  // Register signal handlers
  std::signal(SIGTERM, signal_handler);
  std::signal(SIGINT, signal_handler);

  // Wait for shutdown signal
  auto wait_result = wait_for_shutdown_signal();

  return wait_result;
}

common::Result<void> Application::wait_for_shutdown_signal() {
  std::chrono::milliseconds check_interval(1000);

  while (!shutdown_requested_ && is_running()) {
    std::this_thread::sleep_for(check_interval);

    // TODO: Collect diagnostics and update system state
    // - CPU usage
    // - Memory usage
    // - Disk usage
    // - Queue depth
    // - Component heartbeats
  }

  return common::Result<void>();
}

common::Result<void> Application::cleanup() {
  if (read_model_) {
    read_model_->clear_cache();
  }

  common::Logger::debug("Application cleanup completed");
  return common::Result<void>();
}

void Application::request_shutdown() {
  common::Logger::warn("Shutdown requested");
  shutdown_requested_ = true;
}

AppState Application::current_state() const {
  return state_manager_->current_state();
}

std::shared_ptr<models::SystemState> Application::get_system_state() {
  if (sys_state_manager_) {
    auto result = sys_state_manager_->get_current_state();
    if (result.is_ok()) {
      return result.value();
    }
  }
  return nullptr;
}

std::shared_ptr<ReadModel> Application::get_read_model() {
  return read_model_;
}

bool Application::is_running() const {
  auto state = current_state();
  return state == AppState::READY || state == AppState::RUNNING ||
         state == AppState::WARNING || state == AppState::DEGRADED;
}

bool Application::is_shutting_down() const { return shutdown_requested_; }

}  // namespace application
