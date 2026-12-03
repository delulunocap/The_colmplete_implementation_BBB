#include "event_repository.hpp"
#include "../common/logger.hpp"
#include "../common/time_utils.hpp"
#include <sqlite3.h>
#include <chrono>

namespace repositories {

std::shared_ptr<models::Event> EventRepository::row_to_event(sqlite3_stmt* stmt) {
  if (!stmt) return nullptr;
  try {
    const char* id_str = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 0));
    const char* event_type = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 1));
    const char* message = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 2));

    auto event = std::make_shared<models::Event>(
        common::UUID(id_str ? id_str : ""),
        event_type ? event_type : "",
        message ? message : "",
        std::chrono::system_clock::now()
    );
    return event;
  } catch (const std::exception& e) {
    common::Logger::error("Failed to convert row to event: %s", e.what());
    return nullptr;
  }
}

common::Result<std::shared_ptr<models::Event>> EventRepository::create(
    const std::shared_ptr<models::Event>& event) {
  if (!event) {
    return common::Error(common::ErrorCode::INVALID_ARGUMENT, "Event cannot be null");
  }

  sqlite3_stmt* stmt = nullptr;
  try {
    auto conn_result = database::ConnectionFactory::acquire_connection();
    if (!conn_result.is_ok()) return conn_result.error();

    auto conn = conn_result.value();
    if (!conn->is_valid()) {
      return common::Error(common::ErrorCode::DATABASE_CONNECTION_FAILED, "Invalid connection");
    }

    const char* sql = "INSERT INTO events (id, event_type, message, created_at) VALUES (?, ?, ?, ?);";
    int rc = sqlite3_prepare_v2(conn->get(), sql, -1, &stmt, nullptr);

    if (rc != SQLITE_OK) {
      return common::Error(common::ErrorCode::DATABASE_QUERY_FAILED, "Failed to prepare");
    }

    std::string id_str = event->id().to_string();
    std::string now = common::current_iso8601();

    sqlite3_bind_text(stmt, 1, id_str.c_str(), -1, SQLITE_STATIC);
    sqlite3_bind_text(stmt, 2, event->event_type().c_str(), -1, SQLITE_STATIC);
    sqlite3_bind_text(stmt, 3, event->message().c_str(), -1, SQLITE_STATIC);
    sqlite3_bind_text(stmt, 4, now.c_str(), -1, SQLITE_STATIC);

    rc = sqlite3_step(stmt);
    sqlite3_finalize(stmt);

    if (rc != SQLITE_DONE) {
      return common::Error(common::ErrorCode::DATABASE_QUERY_FAILED, "Failed to create event");
    }

    common::Logger::info("Event created: %s", id_str.c_str());
    return event;
  } catch (const std::exception& e) {
    if (stmt) sqlite3_finalize(stmt);
    common::Logger::error("Create event failed: %s", e.what());
    return common::Error(common::ErrorCode::INTERNAL_ERROR, e.what());
  }
}

common::Result<std::vector<std::shared_ptr<models::Event>>> EventRepository::read_recent(size_t limit) {
  std::vector<std::shared_ptr<models::Event>> events;

  try {
    auto conn_result = database::ConnectionFactory::acquire_connection();
    if (!conn_result.is_ok()) return conn_result.error();

    auto conn = conn_result.value();
    if (!conn->is_valid()) {
      return common::Error(common::ErrorCode::DATABASE_CONNECTION_FAILED, "Invalid connection");
    }

    const char* sql = "SELECT id, event_type, message, created_at FROM events ORDER BY created_at DESC LIMIT ?;";
    sqlite3_stmt* stmt = nullptr;
    int rc = sqlite3_prepare_v2(conn->get(), sql, -1, &stmt, nullptr);

    if (rc != SQLITE_OK) {
      return common::Error(common::ErrorCode::DATABASE_QUERY_FAILED, "Failed to prepare");
    }

    sqlite3_bind_int(stmt, 1, limit);

    while (sqlite3_step(stmt) == SQLITE_ROW) {
      auto event = row_to_event(stmt);
      if (event) events.push_back(event);
    }

    sqlite3_finalize(stmt);
    return events;
  } catch (const std::exception& e) {
    common::Logger::error("Read recent events failed: %s", e.what());
    return common::Error(common::ErrorCode::INTERNAL_ERROR, e.what());
  }
}

common::Result<std::vector<std::shared_ptr<models::Event>>> EventRepository::query_by_type(
    const std::string& type, size_t limit) {
  std::vector<std::shared_ptr<models::Event>> events;

  try {
    auto conn_result = database::ConnectionFactory::acquire_connection();
    if (!conn_result.is_ok()) return conn_result.error();

    auto conn = conn_result.value();
    if (!conn->is_valid()) {
      return common::Error(common::ErrorCode::DATABASE_CONNECTION_FAILED, "Invalid connection");
    }

    const char* sql = "SELECT id, event_type, message, created_at FROM events WHERE event_type = ? ORDER BY created_at DESC LIMIT ?;";
    sqlite3_stmt* stmt = nullptr;
    int rc = sqlite3_prepare_v2(conn->get(), sql, -1, &stmt, nullptr);

    if (rc != SQLITE_OK) {
      return common::Error(common::ErrorCode::DATABASE_QUERY_FAILED, "Failed to prepare");
    }

    sqlite3_bind_text(stmt, 1, type.c_str(), -1, SQLITE_STATIC);
    sqlite3_bind_int(stmt, 2, limit);

    while (sqlite3_step(stmt) == SQLITE_ROW) {
      auto event = row_to_event(stmt);
      if (event) events.push_back(event);
    }

    sqlite3_finalize(stmt);
    return events;
  } catch (const std::exception& e) {
    common::Logger::error("Query events by type failed: %s", e.what());
    return common::Error(common::ErrorCode::INTERNAL_ERROR, e.what());
  }
}

common::Result<void> EventRepository::delete_older_than_days(int days) {
  sqlite3_stmt* stmt = nullptr;
  try {
    auto conn_result = database::ConnectionFactory::acquire_connection();
    if (!conn_result.is_ok()) return conn_result.error();

    auto conn = conn_result.value();
    if (!conn->is_valid()) {
      return common::Error(common::ErrorCode::DATABASE_CONNECTION_FAILED, "Invalid connection");
    }

    const char* sql = "DELETE FROM events WHERE created_at < datetime('now', ? || ' days');";
    int rc = sqlite3_prepare_v2(conn->get(), sql, -1, &stmt, nullptr);

    if (rc != SQLITE_OK) {
      return common::Error(common::ErrorCode::DATABASE_QUERY_FAILED, "Failed to prepare");
    }

    std::string days_str = "-" + std::to_string(days);
    sqlite3_bind_text(stmt, 1, days_str.c_str(), -1, SQLITE_TRANSIENT);

    rc = sqlite3_step(stmt);
    sqlite3_finalize(stmt);

    if (rc != SQLITE_DONE) {
      return common::Error(common::ErrorCode::DATABASE_QUERY_FAILED, "Failed to delete");
    }

    common::Logger::info("Deleted events older than %d days", days);
    return common::Result<void>();
  } catch (const std::exception& e) {
    if (stmt) sqlite3_finalize(stmt);
    common::Logger::error("Delete events failed: %s", e.what());
    return common::Error(common::ErrorCode::INTERNAL_ERROR, e.what());
  }
}

} // namespace repositories
