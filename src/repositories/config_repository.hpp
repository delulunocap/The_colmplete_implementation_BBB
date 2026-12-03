#pragma once
#include "../common/result.hpp"
#include "../database/connection_factory.hpp"
#include <string>

namespace repositories {

class ConfigRepository {
public:
  common::Result<std::string> get(const std::string& key);
  common::Result<void> set(const std::string& key, const std::string& value);
};

} // namespace repositories
