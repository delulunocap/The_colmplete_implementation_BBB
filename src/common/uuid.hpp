#pragma once

#include <string>
#include <random>
#include <sstream>
#include <iomanip>

namespace common {

class UUID {
public:
  UUID();
  explicit UUID(const std::string& str);

  static UUID generate();

  std::string to_string() const;
  bool operator==(const UUID& other) const;
  bool operator!=(const UUID& other) const;
  bool operator<(const UUID& other) const;

private:
  std::string uuid_;

  static std::string generate_v4();
};

} // namespace common
