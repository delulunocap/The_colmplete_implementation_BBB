#pragma once

#include <sqlite3.h>
#include <string>
#include <memory>
#include <queue>
#include <mutex>
#include "../common/result.hpp"
#include "../common/thread_utils.hpp"

namespace database {

// RAII wrapper for SQLite connection
class Connection {
public:
  explicit Connection(sqlite3* db) : db_(db) {}

  ~Connection() {
    if (db_) {
      sqlite3_close(db_);
      db_ = nullptr;
    }
  }

  sqlite3* get() const { return db_; }

  bool is_valid() const { return db_ != nullptr; }

  // Prevent copying
  Connection(const Connection&) = delete;
  Connection& operator=(const Connection&) = delete;

  // Allow moving
  Connection(Connection&& other) noexcept : db_(other.db_) {
    other.db_ = nullptr;
  }

  Connection& operator=(Connection&& other) noexcept {
    if (this != &other) {
      if (db_) {
        sqlite3_close(db_);
      }
      db_ = other.db_;
      other.db_ = nullptr;
    }
    return *this;
  }

private:
  sqlite3* db_;
};

// Connection pool for thread-safe access
class ConnectionPool {
public:
  explicit ConnectionPool(const std::string& db_path, size_t pool_size = 5);
  ~ConnectionPool();

  // Get connection from pool (blocks if none available)
  common::Result<std::shared_ptr<Connection>> acquire(
      std::chrono::milliseconds timeout = std::chrono::milliseconds(-1));

  // Return connection to pool
  void release(std::shared_ptr<Connection> conn);

  // Get pool stats
  size_t available() const;
  size_t size() const { return pool_size_; }

  // Test connection
  bool test_connection() const;

private:
  std::string db_path_;
  size_t pool_size_;
  std::queue<std::shared_ptr<Connection>> available_connections_;
  mutable std::mutex pool_mutex_;
  std::condition_variable cv_available_;
  size_t active_connections_;
};

// Factory for database connections and pools
class ConnectionFactory {
public:
  // Initialize with database path and pool size
  static common::Result<void> initialize(const std::string& db_path, size_t pool_size = 5);

  // Get the connection pool instance
  static std::shared_ptr<ConnectionPool> instance();

  // Shutdown the connection pool
  static void shutdown();

  // Acquire connection from pool
  static common::Result<std::shared_ptr<Connection>> acquire_connection(
      std::chrono::milliseconds timeout = std::chrono::milliseconds(-1));

  // Test database connection
  static bool test_connection();

private:
  static std::shared_ptr<ConnectionPool> instance_;
  static std::mutex instance_mutex_;

  ConnectionFactory() = delete;
};

// RAII helper for checking out connections
class ScopedConnection {
public:
  explicit ScopedConnection(std::chrono::milliseconds timeout = std::chrono::milliseconds(-1)) {
    auto result = ConnectionFactory::acquire_connection(timeout);
    if (result.is_ok()) {
      connection_ = result.value();
    }
  }

  ~ScopedConnection() {
    if (connection_) {
      ConnectionFactory::instance()->release(connection_);
    }
  }

  sqlite3* get() const {
    return connection_ ? connection_->get() : nullptr;
  }

  bool is_valid() const {
    return connection_ && connection_->is_valid();
  }

  std::shared_ptr<Connection> connection() const {
    return connection_;
  }

private:
  std::shared_ptr<Connection> connection_;
};

} // namespace database
