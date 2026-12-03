#pragma once

#include "i_alarm_repository.hpp"
#include "../database/connection_factory.hpp"

namespace repositories {

class AlarmRepository : public IAlarmRepository {
public:
  common::Result<std::shared_ptr<models::Alarm>> create(const std::shared_ptr<models::Alarm>& alarm) override;
  common::Result<std::vector<std::shared_ptr<models::Alarm>>> read_active() override;
  common::Result<std::vector<std::shared_ptr<models::Alarm>>> read_recent(size_t limit = 50) override;
  common::Result<void> acknowledge(const common::UUID& id, const std::string& acknowledged_by) override;
  common::Result<void> clear(const common::UUID& id) override;

private:
  static std::shared_ptr<models::Alarm> row_to_alarm(sqlite3_stmt* stmt);
};

} // namespace repositories
