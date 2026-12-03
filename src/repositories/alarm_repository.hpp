#pragma once

#include "i_alarm_repository.hpp"
#include "../database/connection_factory.hpp"

namespace repositories {

class AlarmRepository : public IAlarmRepository {
public:
  common::Result<std::shared_ptr<models::Alarm>> create(const std::shared_ptr<models::Alarm>& alarm) override;
  common::Result<std::shared_ptr<models::Alarm>> read(const common::UUID& id) override;
  common::Result<std::vector<std::shared_ptr<models::Alarm>>> read_by_state(models::AlarmState state, int limit = 100, int offset = 0) override;
  common::Result<std::vector<std::shared_ptr<models::Alarm>>> read_active() override;
  common::Result<std::vector<std::shared_ptr<models::Alarm>>> read_by_severity(models::AlarmSeverity severity, int limit = 100) override;
  common::Result<std::vector<std::shared_ptr<models::Alarm>>> read_history(const std::chrono::system_clock::time_point& from, const std::chrono::system_clock::time_point& to, int limit = 100, int offset = 0) override;
  common::Result<void> update(const std::shared_ptr<models::Alarm>& alarm) override;
  common::Result<void> delete_older_than(const std::chrono::system_clock::time_point& before) override;

private:
  static std::shared_ptr<models::Alarm> row_to_alarm(sqlite3_stmt* stmt);
};

} // namespace repositories
