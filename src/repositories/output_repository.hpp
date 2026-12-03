#pragma once
#include "i_output_repository.hpp"
#include "../database/connection_factory.hpp"

namespace repositories {
class OutputRepository : public IOutputRepository {
public:
  common::Result<std::shared_ptr<models::OutputDevice>> create(const std::shared_ptr<models::OutputDevice>& output) override;
  common::Result<std::vector<std::shared_ptr<models::OutputDevice>>> read_all() override;
  common::Result<void> update_state(const common::UUID& id, const std::string& state) override;
private:
  static std::shared_ptr<models::OutputDevice> row_to_output(sqlite3_stmt* stmt);
};
} // namespace repositories
