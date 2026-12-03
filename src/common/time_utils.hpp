#pragma once

#include <chrono>
#include <string>
#include <ctime>
#include <iomanip>
#include <sstream>

namespace common {

using Clock = std::chrono::system_clock;
using TimePoint = std::chrono::system_clock::time_point;
using Duration = std::chrono::system_clock::duration;
using Milliseconds = std::chrono::milliseconds;
using Seconds = std::chrono::seconds;

// Get current time
inline TimePoint now() {
  return Clock::now();
}

// Convert TimePoint to ISO 8601 string (UTC)
inline std::string to_iso8601(const TimePoint& tp) {
  auto time = Clock::to_time_t(tp);
  auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(tp.time_since_epoch()) % 1000;

  std::ostringstream oss;
  oss << std::put_time(std::gmtime(&time), "%Y-%m-%dT%H:%M:%S");
  oss << '.' << std::setfill('0') << std::setw(3) << ms.count() << 'Z';

  return oss.str();
}

// Convert ISO 8601 string to TimePoint
inline TimePoint from_iso8601(const std::string& iso_str) {
  struct tm tm_struct = {};
  int ms = 0;

  // Parse: 2026-12-02T15:30:45.123Z
  std::istringstream iss(iso_str);
  iss >> std::get_time(&tm_struct, "%Y-%m-%dT%H:%M:%S");

  // Parse milliseconds
  char dot_char;
  if (iss >> dot_char && dot_char == '.') {
    iss >> ms;
  }

  auto time_t_val = timegm(&tm_struct);
  auto tp = Clock::from_time_t(time_t_val);
  tp += Milliseconds(ms);

  return tp;
}

// Get current time as ISO 8601 string
inline std::string current_iso8601() {
  return to_iso8601(now());
}

// Convert TimePoint to Unix timestamp (seconds since epoch)
inline long long to_unix_timestamp(const TimePoint& tp) {
  return std::chrono::duration_cast<Seconds>(tp.time_since_epoch()).count();
}

// Convert Unix timestamp to TimePoint
inline TimePoint from_unix_timestamp(long long seconds) {
  return Clock::from_time_t(seconds);
}

// Get current time as Unix timestamp
inline long long current_unix_timestamp() {
  return to_unix_timestamp(now());
}

// Get milliseconds since epoch
inline long long current_millis() {
  return std::chrono::duration_cast<Milliseconds>(now().time_since_epoch()).count();
}

// Duration formatting
inline std::string format_duration(const Duration& d) {
  auto ms = std::chrono::duration_cast<Milliseconds>(d).count();

  if (ms < 1000) {
    return std::to_string(ms) + "ms";
  }

  auto seconds = ms / 1000;
  if (seconds < 60) {
    return std::to_string(seconds) + "s";
  }

  auto minutes = seconds / 60;
  if (minutes < 60) {
    return std::to_string(minutes) + "m " + std::to_string(seconds % 60) + "s";
  }

  auto hours = minutes / 60;
  return std::to_string(hours) + "h " + std::to_string(minutes % 60) + "m";
}

// Stopwatch for measuring elapsed time
class Stopwatch {
public:
  Stopwatch() : start_(now()), stopped_(false) {}

  void stop() {
    if (!stopped_) {
      end_ = now();
      stopped_ = true;
    }
  }

  Duration elapsed() const {
    if (stopped_) {
      return end_ - start_;
    }
    return now() - start_;
  }

  long long elapsed_ms() const {
    return std::chrono::duration_cast<Milliseconds>(elapsed()).count();
  }

  long long elapsed_seconds() const {
    return std::chrono::duration_cast<Seconds>(elapsed()).count();
  }

  void reset() {
    start_ = now();
    stopped_ = false;
  }

private:
  TimePoint start_;
  TimePoint end_;
  bool stopped_;
};

} // namespace common
