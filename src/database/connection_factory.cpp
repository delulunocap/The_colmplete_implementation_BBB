#include "connection_factory.hpp"
#include "../common/logger.hpp"
#include <thread>

using common::Lock;

namespace database {

std::shared_ptr<ConnectionPool> ConnectionFactory::instance_;
std::mutex ConnectionFactory::instance_mutex_;

ConnectionPool::ConnectionPool(const std::string& db_path, size_t pool_size)
    : db_path_(db_path), pool_size_(pool_size), active_connections_(0) {
  common::Logger::info("Initializing connection pool: %s (size: %zu)", db_path.c_str(), pool_size);

  // Create initial connections
  for (size_t i = 0; i < pool_size; ++i) {
    sqlite3* db = nullptr;
    int rc = sqlite3_open(db_path_.c_str(), &db);

    if (rc != SQLITE_OK) {
      common::Logger::error("Failed to open database: %s (error: %d)", db_path.c_str(), rc);
      if (db) sqlite3_close(db);
      continue;
    }

    // Enable WAL mode for concurrent access
    char* err_msg = nullptr;
    rc = sqlite3_exec(db, "PRAGMA journal_mode=WAL;", nullptr, nullptr, &err_msg);
    if (rc != SQLITE_OK) {
      common::Logger::warn("Failed to enable WAL: %s", err_msg);
      sqlite3_free(err_msg);
    }

    // Set timeout for busy databases
    sqlite3_busy_timeout(db, 5000); // 5 second timeout

    auto conn = std::make_shared<Connection>(db);
    available_connections_.push(conn);
    common::Logger::debug("Created connection %zu/%zu", i + 1, pool_size);
  }

  common::Logger::info("Connection pool initialized with %zu connections", available_connections_.size());
}

ConnectionPool::~ConnectionPool() {
  common::Logger::info("Closing connection pool");
  std::lock_guard<std::mutex> lock(pool_mutex_);

  while (!available_connections_.empty()) {
    available_connections_.pop();
  }
}

common::Result<std::shared_ptr<Connection>> ConnectionPool::acquire(
    std::chrono::milliseconds timeout) {
  Lock lock(pool_mutex_);

  if (timeout.count() < 0) {
    // Wait indefinitely
    cv_available_.wait(lock, [this] { return !available_connections_.empty(); });
  } else {
    // Wait with timeout
    if (!cv_available_.wait_for(lock, timeout, [this] {
          return !available_connections_.empty();
        })) {
      return common::Error(common::ErrorCode::TIMEOUT,
                          "Connection pool timeout: no connections available");
    }
  }

  if (available_connections_.empty()) {
    return common::Error(common::ErrorCode::DATABASE_CONNECTION_FAILED,
                        "No connections available in pool");
  }

  auto conn = available_connections_.front();
  available_connections_.pop();
  active_connections_++;

  return conn;
}

void ConnectionPool::release(std::shared_ptr<Connection> conn) {
  if (!conn || !conn->is_valid()) {
    if (active_connections_ > 0) {
      active_connections_--;
    }
    return;
  }

  Lock lock(pool_mutex_);
  available_connections_.push(conn);
  active_connections_--;
  cv_available_.notify_one();
}

size_t ConnectionPool::available() const {
  Lock lock(pool_mutex_);
  return available_connections_.size();
}

bool ConnectionPool::test_connection() const {
  Lock lock(pool_mutex_);

  if (available_connections_.empty()) {
    return false;
  }

  auto conn = available_connections_.front();
  if (!conn || !conn->is_valid()) {
    return false;
  }

  // Test with simple query
  sqlite3_stmt* stmt = nullptr;
  int rc = sqlite3_prepare_v2(conn->get(), "SELECT 1;", -1, &stmt, nullptr);

  if (rc != SQLITE_OK) {
    common::Logger::warn("Database test query failed");
    return false;
  }

  sqlite3_finalize(stmt);
  return true;
}

common::Result<void> ConnectionFactory::initialize(const std::string& db_path, size_t pool_size) {
  std::lock_guard<std::mutex> lock(instance_mutex_);

  if (instance_) {
    return common::Error(common::ErrorCode::ALREADY_EXISTS,
                        "Connection factory already initialized");
  }

  try {
    instance_ = std::make_shared<ConnectionPool>(db_path, pool_size);
    common::Logger::info("ConnectionFactory initialized");
    return common::Result<void>();
  } catch (const std::exception& e) {
    common::Logger::error("Failed to initialize ConnectionFactory: %s", e.what());
    return common::Error(common::ErrorCode::DATABASE_CONNECTION_FAILED,
                        std::string("Failed to initialize: ") + e.what());
  }
}

std::shared_ptr<ConnectionPool> ConnectionFactory::instance() {
  std::lock_guard<std::mutex> lock(instance_mutex_);
  return instance_;
}

void ConnectionFactory::shutdown() {
  std::lock_guard<std::mutex> lock(instance_mutex_);
  common::Logger::info("Shutting down ConnectionFactory");
  instance_ = nullptr;
}

common::Result<std::shared_ptr<Connection>> ConnectionFactory::acquire_connection(
    std::chrono::milliseconds timeout) {
  auto pool = instance();
  if (!pool) {
    return common::Error(common::ErrorCode::DATABASE_CONNECTION_FAILED,
                        "ConnectionFactory not initialized");
  }

  return pool->acquire(timeout);
}

bool ConnectionFactory::test_connection() {
  auto pool = instance();
  if (!pool) {
    return false;
  }

  return pool->test_connection();
}

} // namespace database
