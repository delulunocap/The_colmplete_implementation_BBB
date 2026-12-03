#pragma once
#include "i_event_repository.hpp"
#include "../database/connection_factory.hpp"

namespace repositories {
class EventRepository : public IEventRepository {
public:
  common::Result<std::shared_ptr<models::Event>> create(const std::shared_ptr<models::Event>& event) override;
  common::Result<std::vector<std::shared_ptr<models::Event>>> read_recent(size_t limit = 50) override;
  common::Result<std::vector<std::shared_ptr<models::Event>>> query_by_type(const std::string& type, size_t limit = 50) override;
  common::Result<void> delete_older_than_days(int days) override;
private:
  static std::shared_ptr<models::Event> row_to_event(sqlite3_stmt* stmt);
};
} // namespace repositories
