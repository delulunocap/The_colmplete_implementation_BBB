#pragma once
#include "i_rule_repository.hpp"
#include "../database/connection_factory.hpp"

namespace repositories {
class RuleRepository : public IRuleRepository {
public:
  common::Result<std::shared_ptr<models::Rule>> create(const std::shared_ptr<models::Rule>& rule) override;
  common::Result<std::vector<std::shared_ptr<models::Rule>>> read_all() override;
  common::Result<void> update(const std::shared_ptr<models::Rule>& rule) override;
};
} // namespace repositories
