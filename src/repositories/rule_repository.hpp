#pragma once
#include "i_rule_repository.hpp"
#include "../database/connection_factory.hpp"

namespace repositories {
class RuleRepository : public IRuleRepository {
public:
  common::Result<std::shared_ptr<models::Rule>> create(std::shared_ptr<models::Rule> rule) override;
  common::Result<std::shared_ptr<models::Rule>> get_by_id(const common::UUID& id) const override;
  common::Result<std::vector<std::shared_ptr<models::Rule>>> get_all() const override;
  common::Result<std::vector<std::shared_ptr<models::Rule>>> get_by_sensor(const common::UUID& sensor_id) const override;
  common::Result<std::vector<std::shared_ptr<models::Rule>>> get_by_output(const common::UUID& output_id) const override;
  common::Result<void> update(std::shared_ptr<models::Rule> rule) override;
  common::Result<void> delete_by_id(const common::UUID& id) override;
  common::Result<int> count() const override;

private:
  static std::shared_ptr<models::Rule> row_to_rule(sqlite3_stmt* stmt);
};
} // namespace repositories
