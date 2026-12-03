#include "rule_repository.hpp"
#include "../common/logger.hpp"
#include "../common/time_utils.hpp"
#include <sqlite3.h>

namespace repositories {

std::shared_ptr<models::Rule> RuleRepository::row_to_rule(sqlite3_stmt* stmt) {
  if (!stmt) return nullptr;
  try {
    const char* id_str = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 0));
    const char* sensor_id_str = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 1));
    const char* output_id_str = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 2));
    int op_int = sqlite3_column_int(stmt, 3);
    double threshold = sqlite3_column_double(stmt, 4);
    int action_int = sqlite3_column_int(stmt, 5);
    int priority = sqlite3_column_int(stmt, 6);

    auto rule = std::make_shared<models::Rule>(
        common::UUID(id_str ? id_str : ""),
        common::UUID(sensor_id_str ? sensor_id_str : ""),
        common::UUID(output_id_str ? output_id_str : ""),
        static_cast<models::RuleOperator>(op_int % 6),
        static_cast<float>(threshold),
        static_cast<models::RuleAction>(action_int % 3),
        priority
    );
    return rule;
  } catch (const std::exception& e) {
    common::Logger::error("Failed to convert row to rule: %s", e.what());
    return nullptr;
  }
}

common::Result<std::shared_ptr<models::Rule>> RuleRepository::create(
    std::shared_ptr<models::Rule> rule) {
  if (!rule) {
    return common::Error(common::ErrorCode::INVALID_ARGUMENT, "Rule cannot be null");
  }

  sqlite3_stmt* stmt = nullptr;
  try {
    auto conn_result = database::ConnectionFactory::acquire_connection();
    if (!conn_result.is_ok()) return conn_result.error();

    auto conn = conn_result.value();
    if (!conn->is_valid()) {
      return common::Error(common::ErrorCode::DATABASE_CONNECTION_FAILED, "Invalid connection");
    }

    const char* sql = "INSERT INTO rules (id, sensor_id, output_id, operator, threshold, action, priority, created_at, updated_at) VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?);";
    int rc = sqlite3_prepare_v2(conn->get(), sql, -1, &stmt, nullptr);

    if (rc != SQLITE_OK) {
      return common::Error(common::ErrorCode::DATABASE_QUERY_FAILED, "Failed to prepare");
    }

    std::string id_str = rule->id().to_string();
    std::string sensor_id_str = rule->sensor_id().to_string();
    std::string output_id_str = rule->output_id().to_string();
    std::string now = common::current_iso8601();

    sqlite3_bind_text(stmt, 1, id_str.c_str(), -1, SQLITE_STATIC);
    sqlite3_bind_text(stmt, 2, sensor_id_str.c_str(), -1, SQLITE_STATIC);
    sqlite3_bind_text(stmt, 3, output_id_str.c_str(), -1, SQLITE_STATIC);
    sqlite3_bind_int(stmt, 4, static_cast<int>(rule->op()));
    sqlite3_bind_double(stmt, 5, rule->threshold());
    sqlite3_bind_int(stmt, 6, static_cast<int>(rule->action()));
    sqlite3_bind_int(stmt, 7, rule->priority());
    sqlite3_bind_text(stmt, 8, now.c_str(), -1, SQLITE_STATIC);
    sqlite3_bind_text(stmt, 9, now.c_str(), -1, SQLITE_STATIC);

    rc = sqlite3_step(stmt);
    sqlite3_finalize(stmt);

    if (rc != SQLITE_DONE) {
      return common::Error(common::ErrorCode::DATABASE_QUERY_FAILED, "Failed to create rule");
    }

    common::Logger::info("Rule created: %s", id_str.c_str());
    return rule;
  } catch (const std::exception& e) {
    if (stmt) sqlite3_finalize(stmt);
    common::Logger::error("Create rule failed: %s", e.what());
    return common::Error(common::ErrorCode::INTERNAL_ERROR, e.what());
  }
}

common::Result<std::shared_ptr<models::Rule>> RuleRepository::get_by_id(const common::UUID& id) const {
  try {
    auto conn_result = database::ConnectionFactory::acquire_connection();
    if (!conn_result.is_ok()) return conn_result.error();

    auto conn = conn_result.value();
    if (!conn->is_valid()) {
      return common::Error(common::ErrorCode::DATABASE_CONNECTION_FAILED, "Invalid connection");
    }

    const char* sql = "SELECT id, sensor_id, output_id, operator, threshold, action, priority, created_at, updated_at FROM rules WHERE id = ?;";
    sqlite3_stmt* stmt = nullptr;
    int rc = sqlite3_prepare_v2(conn->get(), sql, -1, &stmt, nullptr);

    if (rc != SQLITE_OK) {
      return common::Error(common::ErrorCode::DATABASE_QUERY_FAILED, "Failed to prepare");
    }

    std::string id_str = id.to_string();
    sqlite3_bind_text(stmt, 1, id_str.c_str(), -1, SQLITE_STATIC);

    if (sqlite3_step(stmt) == SQLITE_ROW) {
      auto rule = row_to_rule(stmt);
      sqlite3_finalize(stmt);
      if (rule) return rule;
      return common::Error(common::ErrorCode::NOT_FOUND, "Rule not found");
    }

    sqlite3_finalize(stmt);
    return common::Error(common::ErrorCode::NOT_FOUND, "Rule not found");
  } catch (const std::exception& e) {
    common::Logger::error("Get rule by id failed: %s", e.what());
    return common::Error(common::ErrorCode::INTERNAL_ERROR, e.what());
  }
}

common::Result<std::vector<std::shared_ptr<models::Rule>>> RuleRepository::get_all() const {
  std::vector<std::shared_ptr<models::Rule>> rules;
  try {
    auto conn_result = database::ConnectionFactory::acquire_connection();
    if (!conn_result.is_ok()) return conn_result.error();

    auto conn = conn_result.value();
    if (!conn->is_valid()) {
      return common::Error(common::ErrorCode::DATABASE_CONNECTION_FAILED, "Invalid connection");
    }

    const char* sql = "SELECT id, sensor_id, output_id, operator, threshold, action, priority, created_at, updated_at FROM rules ORDER BY priority DESC;";
    sqlite3_stmt* stmt = nullptr;
    int rc = sqlite3_prepare_v2(conn->get(), sql, -1, &stmt, nullptr);

    if (rc != SQLITE_OK) {
      return common::Error(common::ErrorCode::DATABASE_QUERY_FAILED, "Failed to prepare");
    }

    while (sqlite3_step(stmt) == SQLITE_ROW) {
      auto rule = row_to_rule(stmt);
      if (rule) rules.push_back(rule);
    }

    sqlite3_finalize(stmt);
    return rules;
  } catch (const std::exception& e) {
    common::Logger::error("Get all rules failed: %s", e.what());
    return common::Error(common::ErrorCode::INTERNAL_ERROR, e.what());
  }
}

common::Result<std::vector<std::shared_ptr<models::Rule>>> RuleRepository::get_by_sensor(
    const common::UUID& sensor_id) const {
  std::vector<std::shared_ptr<models::Rule>> rules;
  try {
    auto conn_result = database::ConnectionFactory::acquire_connection();
    if (!conn_result.is_ok()) return conn_result.error();

    auto conn = conn_result.value();
    if (!conn->is_valid()) {
      return common::Error(common::ErrorCode::DATABASE_CONNECTION_FAILED, "Invalid connection");
    }

    const char* sql = "SELECT id, sensor_id, output_id, operator, threshold, action, priority, created_at, updated_at FROM rules WHERE sensor_id = ? ORDER BY priority DESC;";
    sqlite3_stmt* stmt = nullptr;
    int rc = sqlite3_prepare_v2(conn->get(), sql, -1, &stmt, nullptr);

    if (rc != SQLITE_OK) {
      return common::Error(common::ErrorCode::DATABASE_QUERY_FAILED, "Failed to prepare");
    }

    std::string sensor_id_str = sensor_id.to_string();
    sqlite3_bind_text(stmt, 1, sensor_id_str.c_str(), -1, SQLITE_STATIC);

    while (sqlite3_step(stmt) == SQLITE_ROW) {
      auto rule = row_to_rule(stmt);
      if (rule) rules.push_back(rule);
    }

    sqlite3_finalize(stmt);
    return rules;
  } catch (const std::exception& e) {
    common::Logger::error("Get rules by sensor failed: %s", e.what());
    return common::Error(common::ErrorCode::INTERNAL_ERROR, e.what());
  }
}

common::Result<std::vector<std::shared_ptr<models::Rule>>> RuleRepository::get_by_output(
    const common::UUID& output_id) const {
  std::vector<std::shared_ptr<models::Rule>> rules;
  try {
    auto conn_result = database::ConnectionFactory::acquire_connection();
    if (!conn_result.is_ok()) return conn_result.error();

    auto conn = conn_result.value();
    if (!conn->is_valid()) {
      return common::Error(common::ErrorCode::DATABASE_CONNECTION_FAILED, "Invalid connection");
    }

    const char* sql = "SELECT id, sensor_id, output_id, operator, threshold, action, priority, created_at, updated_at FROM rules WHERE output_id = ? ORDER BY priority DESC;";
    sqlite3_stmt* stmt = nullptr;
    int rc = sqlite3_prepare_v2(conn->get(), sql, -1, &stmt, nullptr);

    if (rc != SQLITE_OK) {
      return common::Error(common::ErrorCode::DATABASE_QUERY_FAILED, "Failed to prepare");
    }

    std::string output_id_str = output_id.to_string();
    sqlite3_bind_text(stmt, 1, output_id_str.c_str(), -1, SQLITE_STATIC);

    while (sqlite3_step(stmt) == SQLITE_ROW) {
      auto rule = row_to_rule(stmt);
      if (rule) rules.push_back(rule);
    }

    sqlite3_finalize(stmt);
    return rules;
  } catch (const std::exception& e) {
    common::Logger::error("Get rules by output failed: %s", e.what());
    return common::Error(common::ErrorCode::INTERNAL_ERROR, e.what());
  }
}

common::Result<void> RuleRepository::update(std::shared_ptr<models::Rule> rule) {
  if (!rule) {
    return common::Error(common::ErrorCode::INVALID_ARGUMENT, "Rule cannot be null");
  }

  sqlite3_stmt* stmt = nullptr;
  try {
    auto conn_result = database::ConnectionFactory::acquire_connection();
    if (!conn_result.is_ok()) return conn_result.error();

    auto conn = conn_result.value();
    if (!conn->is_valid()) {
      return common::Error(common::ErrorCode::DATABASE_CONNECTION_FAILED, "Invalid connection");
    }

    const char* sql = "UPDATE rules SET sensor_id = ?, output_id = ?, operator = ?, threshold = ?, action = ?, priority = ?, updated_at = ? WHERE id = ?;";
    int rc = sqlite3_prepare_v2(conn->get(), sql, -1, &stmt, nullptr);

    if (rc != SQLITE_OK) {
      return common::Error(common::ErrorCode::DATABASE_QUERY_FAILED, "Failed to prepare");
    }

    std::string id_str = rule->id().to_string();
    std::string sensor_id_str = rule->sensor_id().to_string();
    std::string output_id_str = rule->output_id().to_string();
    std::string now = common::current_iso8601();

    sqlite3_bind_text(stmt, 1, sensor_id_str.c_str(), -1, SQLITE_STATIC);
    sqlite3_bind_text(stmt, 2, output_id_str.c_str(), -1, SQLITE_STATIC);
    sqlite3_bind_int(stmt, 3, static_cast<int>(rule->op()));
    sqlite3_bind_double(stmt, 4, rule->threshold());
    sqlite3_bind_int(stmt, 5, static_cast<int>(rule->action()));
    sqlite3_bind_int(stmt, 6, rule->priority());
    sqlite3_bind_text(stmt, 7, now.c_str(), -1, SQLITE_STATIC);
    sqlite3_bind_text(stmt, 8, id_str.c_str(), -1, SQLITE_STATIC);

    rc = sqlite3_step(stmt);
    sqlite3_finalize(stmt);

    if (rc != SQLITE_DONE) {
      return common::Error(common::ErrorCode::DATABASE_QUERY_FAILED, "Failed to update rule");
    }

    common::Logger::info("Rule updated: %s", id_str.c_str());
    return common::Result<void>();
  } catch (const std::exception& e) {
    if (stmt) sqlite3_finalize(stmt);
    common::Logger::error("Update rule failed: %s", e.what());
    return common::Error(common::ErrorCode::INTERNAL_ERROR, e.what());
  }
}

common::Result<void> RuleRepository::delete_by_id(const common::UUID& id) {
  sqlite3_stmt* stmt = nullptr;
  try {
    auto conn_result = database::ConnectionFactory::acquire_connection();
    if (!conn_result.is_ok()) return conn_result.error();

    auto conn = conn_result.value();
    if (!conn->is_valid()) {
      return common::Error(common::ErrorCode::DATABASE_CONNECTION_FAILED, "Invalid connection");
    }

    const char* sql = "DELETE FROM rules WHERE id = ?;";
    int rc = sqlite3_prepare_v2(conn->get(), sql, -1, &stmt, nullptr);

    if (rc != SQLITE_OK) {
      return common::Error(common::ErrorCode::DATABASE_QUERY_FAILED, "Failed to prepare");
    }

    std::string id_str = id.to_string();
    sqlite3_bind_text(stmt, 1, id_str.c_str(), -1, SQLITE_STATIC);

    rc = sqlite3_step(stmt);
    sqlite3_finalize(stmt);

    if (rc != SQLITE_DONE) {
      return common::Error(common::ErrorCode::DATABASE_QUERY_FAILED, "Failed to delete rule");
    }

    common::Logger::info("Rule deleted: %s", id_str.c_str());
    return common::Result<void>();
  } catch (const std::exception& e) {
    if (stmt) sqlite3_finalize(stmt);
    common::Logger::error("Delete rule failed: %s", e.what());
    return common::Error(common::ErrorCode::INTERNAL_ERROR, e.what());
  }
}

common::Result<int> RuleRepository::count() const {
  try {
    auto conn_result = database::ConnectionFactory::acquire_connection();
    if (!conn_result.is_ok()) return conn_result.error();

    auto conn = conn_result.value();
    if (!conn->is_valid()) {
      return common::Error(common::ErrorCode::DATABASE_CONNECTION_FAILED, "Invalid connection");
    }

    const char* sql = "SELECT COUNT(*) FROM rules;";
    sqlite3_stmt* stmt = nullptr;
    int rc = sqlite3_prepare_v2(conn->get(), sql, -1, &stmt, nullptr);

    if (rc != SQLITE_OK) {
      return common::Error(common::ErrorCode::DATABASE_QUERY_FAILED, "Failed to prepare");
    }

    int count = 0;
    if (sqlite3_step(stmt) == SQLITE_ROW) {
      count = sqlite3_column_int(stmt, 0);
    }

    sqlite3_finalize(stmt);
    return count;
  } catch (const std::exception& e) {
    common::Logger::error("Count rules failed: %s", e.what());
    return common::Error(common::ErrorCode::INTERNAL_ERROR, e.what());
  }
}

} // namespace repositories
