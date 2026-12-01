#pragma once

#include "../common/uuid.hpp"
#include "../services/diagnostics_service.hpp"
#include "response.hpp"
#include <memory>
#include <string>

namespace api {

class DiagnosticsController {
public:
  explicit DiagnosticsController(
    std::shared_ptr<services::DiagnosticsService> diagnostics_service);

  // GET /api/v1/diagnostics - Get all system metrics
  ApiResponse<std::string> get_diagnostics() const;

  // GET /api/v1/diagnostics/health - Health check
  ApiResponse<std::string> get_health() const;

  // GET /api/v1/diagnostics/cpu - CPU usage
  ApiResponse<std::string> get_cpu() const;

  // GET /api/v1/diagnostics/memory - Memory usage
  ApiResponse<std::string> get_memory() const;

  // GET /api/v1/diagnostics/disk - Disk usage
  ApiResponse<std::string> get_disk() const;

  // GET /api/v1/diagnostics/uptime - System uptime
  ApiResponse<std::string> get_uptime() const;

  // GET /api/v1/diagnostics/state - System state
  ApiResponse<std::string> get_state() const;

private:
  std::shared_ptr<services::DiagnosticsService> diagnostics_service_;
};

} // namespace api
