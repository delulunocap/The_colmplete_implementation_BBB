#pragma once

#include "../common/result.hpp"
#include "../common/uuid.hpp"
#include "../models/alarm.hpp"
#include <vector>
#include <memory>
#include <chrono>

namespace repositories {

class IAlarmRepository {
public:
  virtual ~IAlarmRepository() = default;

  virtual common::Result<std::shared_ptr<models::Alarm>> create(
    const std::shared_ptr<models::Alarm>& alarm) = 0;

  virtual common::Result<std::shared_ptr<models::Alarm>> read(
    const common::UUID& id) = 0;

  virtual common::Result<std::vector<std::shared_ptr<models::Alarm>>>
    read_by_state(models::AlarmState state, int limit = 100, int offset = 0) = 0;

  virtual common::Result<std::vector<std::shared_ptr<models::Alarm>>>
    read_active() = 0;

  virtual common::Result<std::vector<std::shared_ptr<models::Alarm>>>
    read_by_severity(models::AlarmSeverity severity, int limit = 100) = 0;

  virtual common::Result<std::vector<std::shared_ptr<models::Alarm>>>
    read_history(
      const std::chrono::system_clock::time_point& from,
      const std::chrono::system_clock::time_point& to,
      int limit = 100,
      int offset = 0) = 0;

  virtual common::Result<void> update(
    const std::shared_ptr<models::Alarm>& alarm) = 0;

  virtual common::Result<void> delete_older_than(
    const std::chrono::system_clock::time_point& before) = 0;
};

} // namespace repositories
