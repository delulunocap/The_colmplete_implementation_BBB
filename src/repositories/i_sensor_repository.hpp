#pragma once

#include "../common/result.hpp"
#include "../common/uuid.hpp"
#include "../models/sensor.hpp"
#include <vector>
#include <memory>

namespace repositories {

class ISensorRepository {
public:
  virtual ~ISensorRepository() = default;

  virtual common::Result<std::shared_ptr<models::Sensor>> create(
    const std::shared_ptr<models::Sensor>& sensor) = 0;

  virtual common::Result<std::shared_ptr<models::Sensor>> read(
    const common::UUID& id) = 0;

  virtual common::Result<std::vector<std::shared_ptr<models::Sensor>>> read_all() = 0;

  virtual common::Result<std::vector<std::shared_ptr<models::Sensor>>> read_enabled_only() = 0;

  virtual common::Result<void> update(
    const std::shared_ptr<models::Sensor>& sensor) = 0;

  virtual common::Result<void> delete_sensor(const common::UUID& id) = 0;

  virtual common::Result<std::vector<std::shared_ptr<models::Sensor>>> query_by_type(
    models::SensorType type) = 0;

  virtual common::Result<std::vector<std::shared_ptr<models::Sensor>>> query_by_status(
    models::SensorStatus status) = 0;
};

} // namespace repositories
