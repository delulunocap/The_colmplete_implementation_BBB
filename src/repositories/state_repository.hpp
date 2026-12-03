#pragma once
#include "../common/result.hpp"
#include <string>

namespace repositories {

class StateRepository {
public:
  common::Result<void> save_state(const std::string& state);
  common::Result<std::string> load_state();
};

} // namespace repositories
