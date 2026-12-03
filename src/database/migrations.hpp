#pragma once

#include <string>
#include <vector>
#include "../common/result.hpp"

namespace database {

class Migration {
public:
  Migration(int version, const std::string& name, const std::string& sql)
      : version_(version), name_(name), sql_(sql) {}

  int version() const { return version_; }
  const std::string& name() const { return name_; }
  const std::string& sql() const { return sql_; }

private:
  int version_;
  std::string name_;
  std::string sql_;
};

class MigrationManager {
public:
  static common::Result<void> initialize_schema(const std::string& db_path);

  // Apply a single migration
  static common::Result<void> apply_migration(const Migration& migration);

  // Get current schema version
  static common::Result<int> get_schema_version();

  // List all applied migrations
  static common::Result<std::vector<Migration>> get_applied_migrations();

private:
  // Create schema_versions table if not exists
  static common::Result<void> ensure_schema_table();

  // Load all migrations
  static std::vector<Migration> get_all_migrations();
};

} // namespace database
