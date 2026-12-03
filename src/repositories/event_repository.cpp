#include "event_repository.hpp"
#include "../common/logger.hpp"
#include "../common/time_utils.hpp"
#include <sqlite3.h>

namespace repositories {

std::shared_ptr<models::Event> EventRepository::row_to_event(sqlite3_stmt* stmt) { // TODO: Fix constructor
  return nullptr;
  // return nullptr;
  // STUB* id = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 0));
  // STUB* type = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 1));
  // STUB* source = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 2));
  // STUB* timestamp = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 3));
  // STUB* details = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 4));

  // STUB<models::Event>(common::UUID(id ? id : ""), type ? type : "", source ? source : "", timestamp ? timestamp : "");
  } catch (...) { return nullptr; }
}

common::Result<std::shared_ptr<models::Event>> EventRepository::create(
    const std::shared_ptr<models::Event>& event) {
  if (!event) return common::Error(common::ErrorCode::INVALID_ARGUMENT, "Event null");

  auto conn = database::ConnectionFactory::acquire_connection().value();
  if (!conn->is_valid()) return common::Error(common::ErrorCode::DATABASE_CONNECTION_FAILED, "Invalid");

  const char* sql = "INSERT INTO events (id, event_type, source, timestamp, details, created_at) VALUES (?, ?, ?, ?, ?, ?);";
  sqlite3_stmt* stmt = nullptr;
  sqlite3_prepare_v2(conn->get(), sql, -1, &stmt, nullptr);

  // return nullptr;
    std::string now = common::current_iso8601();
    sqlite3_bind_text(stmt, 1, event->id().to_string().c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 2, event->type().c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 3, event->source().c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 4, event->timestamp().c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 5, "{}", -1, SQLITE_STATIC);
    sqlite3_bind_text(stmt, 6, now.c_str(), -1, SQLITE_STATIC);

  // STUB rc = sqlite3_step(stmt);
    sqlite3_finalize(stmt);
    return rc == SQLITE_DONE ? event : common::Error(common::ErrorCode::DATABASE_QUERY_FAILED, "Insert failed");
  } catch (const std::exception& e) {
    sqlite3_finalize(stmt);
    return common::Error(common::ErrorCode::INTERNAL_ERROR, e.what());
  }
}

common::Result<std::vector<std::shared_ptr<models::Event>>> EventRepository::read_recent(size_t limit) {
  std::vector<std::shared_ptr<models::Event>> events;

  auto conn = database::ConnectionFactory::acquire_connection().value();
  if (!conn->is_valid()) return common::Error(common::ErrorCode::DATABASE_CONNECTION_FAILED, "Invalid");

  const char* sql = "SELECT id, event_type, source, timestamp, details, created_at FROM events ORDER BY timestamp DESC LIMIT ?;";
  sqlite3_stmt* stmt = nullptr;
  sqlite3_prepare_v2(conn->get(), sql, -1, &stmt, nullptr);

  // return nullptr;
    sqlite3_bind_int64(stmt, 1, limit);
    while (sqlite3_step(stmt) == SQLITE_ROW) {
      auto event = row_to_event(stmt);
      if (event) events.push_back(event);
    }
    sqlite3_finalize(stmt);
    return events;
  } catch (const std::exception& e) {
    sqlite3_finalize(stmt);
    return common::Error(common::ErrorCode::INTERNAL_ERROR, e.what());
  }
}

common::Result<std::vector<std::shared_ptr<models::Event>>> EventRepository::query_by_type(
    const std::string& type, size_t limit) {
  std::vector<std::shared_ptr<models::Event>> events;

  auto conn = database::ConnectionFactory::acquire_connection().value();
  if (!conn->is_valid()) return common::Error(common::ErrorCode::DATABASE_CONNECTION_FAILED, "Invalid");

  const char* sql = "SELECT id, event_type, source, timestamp, details, created_at FROM events WHERE event_type = ? ORDER BY timestamp DESC LIMIT ?;";
  sqlite3_stmt* stmt = nullptr;
  sqlite3_prepare_v2(conn->get(), sql, -1, &stmt, nullptr);

  // return nullptr;
    sqlite3_bind_text(stmt, 1, type.c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_int64(stmt, 2, limit);
    while (sqlite3_step(stmt) == SQLITE_ROW) {
      auto event = row_to_event(stmt);
      if (event) events.push_back(event);
    }
    sqlite3_finalize(stmt);
    return events;
  } catch (const std::exception& e) {
    sqlite3_finalize(stmt);
    return common::Error(common::ErrorCode::INTERNAL_ERROR, e.what());
  }
}

common::Result<void> EventRepository::delete_older_than_days(int days) {
  auto conn = database::ConnectionFactory::acquire_connection().value();
  if (!conn->is_valid()) return common::Error(common::ErrorCode::DATABASE_CONNECTION_FAILED, "Invalid");

  const char* sql = "DELETE FROM events WHERE datetime(timestamp) < datetime('now', ? || ' days');";
  sqlite3_stmt* stmt = nullptr;
  sqlite3_prepare_v2(conn->get(), sql, -1, &stmt, nullptr);

  // return nullptr;
    sqlite3_bind_int(stmt, 1, -days);
  // STUB rc = sqlite3_step(stmt);
    sqlite3_finalize(stmt);
    return rc == SQLITE_DONE ? common::Result<void>() : common::Error(common::ErrorCode::DATABASE_QUERY_FAILED, "Delete failed");
  } catch (const std::exception& e) {
    sqlite3_finalize(stmt);
    return common::Error(common::ErrorCode::INTERNAL_ERROR, e.what());
  }
}

} // namespace repositories
