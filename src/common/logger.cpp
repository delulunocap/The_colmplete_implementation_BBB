#include "logger.hpp"
#include <iostream>
#include <fstream>
#include <ctime>
#include <iomanip>
#include <sstream>
#include <mutex>

namespace common {

static std::ofstream log_file_;
static std::mutex log_mutex_;
static LogLevel current_level_ = LogLevel::INFO;

static const char* level_to_string(LogLevel level) {
  switch (level) {
    case LogLevel::TRACE:    return "TRACE";
    case LogLevel::DEBUG:    return "DEBUG";
    case LogLevel::INFO:     return "INFO";
    case LogLevel::WARN:     return "WARN";
    case LogLevel::ERR:      return "ERROR";
    case LogLevel::CRITICAL: return "CRITICAL";
    case LogLevel::OFF:      return "OFF";
    default:                 return "UNKNOWN";
  }
}

static std::string get_timestamp() {
  auto now = std::time(nullptr);
  auto tm = *std::localtime(&now);
  std::ostringstream oss;
  oss << std::put_time(&tm, "%Y-%m-%d %H:%M:%S");
  return oss.str();
}

void Logger::initialize(const std::string& log_file, LogLevel level) {
  std::lock_guard<std::mutex> lock(log_mutex_);
  current_level_ = level;

  if (!log_file.empty()) {
    log_file_.open(log_file, std::ios::app);
  }

  info("Logger initialized at level: %s", level_to_string(level));
}

void Logger::shutdown() {
  std::lock_guard<std::mutex> lock(log_mutex_);
  if (log_file_.is_open()) {
    info("Logger shutting down");
    log_file_.close();
  }
}

void Logger::set_level(LogLevel level) {
  std::lock_guard<std::mutex> lock(log_mutex_);
  current_level_ = level;
}

LogLevel Logger::get_level() {
  std::lock_guard<std::mutex> lock(log_mutex_);
  return current_level_;
}

static void log_internal(LogLevel level, const std::string& message) {
  if (level == LogLevel::OFF || level < current_level_) {
    return;
  }

  std::lock_guard<std::mutex> lock(log_mutex_);

  std::string timestamp = get_timestamp();
  std::string formatted = "[" + timestamp + "] [" + level_to_string(level) + "] " + message;

  // Log to stdout (console)
  std::cout << formatted << std::endl;

  // Log to file if open
  if (log_file_.is_open()) {
    log_file_ << formatted << std::endl;
    log_file_.flush();
  }
}

void Logger::trace(const std::string& message) {
  log_internal(LogLevel::TRACE, message);
}

void Logger::debug(const std::string& message) {
  log_internal(LogLevel::DEBUG, message);
}

void Logger::info(const std::string& message) {
  log_internal(LogLevel::INFO, message);
}

void Logger::warn(const std::string& message) {
  log_internal(LogLevel::WARN, message);
}

void Logger::error(const std::string& message) {
  log_internal(LogLevel::ERR, message);
}

void Logger::critical(const std::string& message) {
  log_internal(LogLevel::CRITICAL, message);
}

} // namespace common
