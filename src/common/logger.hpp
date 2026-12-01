#pragma once

#include <string>
#include <memory>

namespace common {

enum class LogLevel {
  TRACE,
  DEBUG,
  INFO,
  WARN,
  ERR,
  CRITICAL,
  OFF
};

class Logger {
public:
  static void initialize(const std::string& log_file = "", LogLevel level = LogLevel::INFO);
  static void shutdown();

  static void set_level(LogLevel level);
  static LogLevel get_level();

  static void trace(const std::string& message);
  static void debug(const std::string& message);
  static void info(const std::string& message);
  static void warn(const std::string& message);
  static void error(const std::string& message);
  static void critical(const std::string& message);

  // Formatted logging
  template <typename... Args>
  static void info(const char* fmt, Args... args) {
    log(LogLevel::INFO, fmt, args...);
  }

  template <typename... Args>
  static void warn(const char* fmt, Args... args) {
    log(LogLevel::WARN, fmt, args...);
  }

  template <typename... Args>
  static void error(const char* fmt, Args... args) {
    log(LogLevel::ERR, fmt, args...);
  }

  template <typename... Args>
  static void debug(const char* fmt, Args... args) {
    log(LogLevel::DEBUG, fmt, args...);
  }

private:
  template <typename... Args>
  static void log(LogLevel level, const char* fmt, Args... args);
};

} // namespace common
