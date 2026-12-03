#pragma once

#include "../common/result.hpp"
#include "../models/event.hpp"
#include <vector>
#include <memory>

namespace repositories {

class IEventRepository {
public:
  virtual ~IEventRepository() = default;
  virtual common::Result<std::shared_ptr<models::Event>> create(const std::shared_ptr<models::Event>& event) = 0;
  virtual common::Result<std::vector<std::shared_ptr<models::Event>>> read_recent(size_t limit = 50) = 0;
  virtual common::Result<std::vector<std::shared_ptr<models::Event>>> query_by_type(const std::string& type, size_t limit = 50) = 0;
  virtual common::Result<void> delete_older_than_days(int days) = 0;
};

} // namespace repositories
