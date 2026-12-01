#include "logger.hpp"
namespace common {
void Logger::initialize(const std::string&, LogLevel) {}
void Logger::shutdown() {}
void Logger::set_level(LogLevel) {}
LogLevel Logger::get_level() { return LogLevel::INFO; }
void Logger::trace(const std::string&) {}
void Logger::debug(const std::string&) {}
void Logger::info(const std::string&) {}
void Logger::warn(const std::string&) {}
void Logger::error(const std::string&) {}
void Logger::critical(const std::string&) {}
}
