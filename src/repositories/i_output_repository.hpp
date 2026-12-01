#pragma once

#include "../common/result.hpp"
#include "../common/uuid.hpp"
#include "../models/output_device.hpp"
#include <vector>
#include <memory>

namespace repositories {

class IOutputRepository {
public:
  virtual ~IOutputRepository() = default;

  virtual common::Result<std::shared_ptr<models::OutputDevice>> create(
    const std::shared_ptr<models::OutputDevice>& output) = 0;

  virtual common::Result<std::shared_ptr<models::OutputDevice>> read(
    const common::UUID& id) = 0;

  virtual common::Result<std::vector<std::shared_ptr<models::OutputDevice>>> read_all() = 0;

  virtual common::Result<std::vector<std::shared_ptr<models::OutputDevice>>> read_enabled_only() = 0;

  virtual common::Result<void> update(
    const std::shared_ptr<models::OutputDevice>& output) = 0;

  virtual common::Result<void> delete_output(const common::UUID& id) = 0;

  virtual common::Result<std::vector<std::shared_ptr<models::OutputDevice>>> query_by_type(
    models::OutputType type) = 0;
};

} // namespace repositories
