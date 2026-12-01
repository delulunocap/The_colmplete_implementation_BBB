#include "uuid.hpp"
#include <random>
#include <iomanip>

namespace common {

UUID::UUID() : uuid_(generate_v4()) {}

UUID::UUID(const std::string& str) : uuid_(str) {}

UUID UUID::generate() {
  return UUID(generate_v4());
}

std::string UUID::to_string() const {
  return uuid_;
}

bool UUID::operator==(const UUID& other) const {
  return uuid_ == other.uuid_;
}

bool UUID::operator!=(const UUID& other) const {
  return uuid_ != other.uuid_;
}

bool UUID::operator<(const UUID& other) const {
  return uuid_ < other.uuid_;
}

std::string UUID::generate_v4() {
  static std::random_device rd;
  static std::mt19937 gen(rd());
  static std::uniform_int_distribution<> dis(0, 15);

  std::stringstream ss;
  for (int i = 0; i < 8; i++) ss << std::hex << dis(gen);
  ss << "-";
  for (int i = 0; i < 4; i++) ss << std::hex << dis(gen);
  ss << "-4";  // Version 4
  for (int i = 0; i < 3; i++) ss << std::hex << dis(gen);
  ss << "-";
  ss << std::hex << (dis(gen) | 0x8);  // Variant RFC4122
  for (int i = 0; i < 3; i++) ss << std::hex << dis(gen);
  ss << "-";
  for (int i = 0; i < 12; i++) ss << std::hex << dis(gen);

  return ss.str();
}

} // namespace common
