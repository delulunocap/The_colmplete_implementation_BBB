#pragma once

#include "../common/result.hpp"
#include "../common/uuid.hpp"
#include "../models/rule.hpp"
#include <memory>
#include <vector>

namespace repositories {

class IRuleRepository {
public:
  virtual ~IRuleRepository() = default;

  virtual common::Result<std::shared_ptr<models::Rule>> create(
    std::shared_ptr<models::Rule> rule) = 0;

  virtual common::Result<std::shared_ptr<models::Rule>> get_by_id(
    const common::UUID& id) const = 0;

  virtual common::Result<std::vector<std::shared_ptr<models::Rule>>> get_all() const = 0;

  virtual common::Result<std::vector<std::shared_ptr<models::Rule>>> get_by_sensor(
    const common::UUID& sensor_id) const = 0;

  virtual common::Result<std::vector<std::shared_ptr<models::Rule>>> get_by_output(
    const common::UUID& output_id) const = 0;

  virtual common::Result<void> update(std::shared_ptr<models::Rule> rule) = 0;

  virtual common::Result<void> delete_by_id(const common::UUID& id) = 0;

  virtual common::Result<int> count() const = 0;
};

} // namespace repositories
