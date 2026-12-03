#pragma once

#include "../common/result.hpp"
#include "../config/config_loader.hpp"
#include "sensor_controller.hpp"
#include "alarm_controller.hpp"
#include <memory>

namespace api {

class ApiServer {
 public:
  ApiServer(int port, const std::string& bind_address);
  ~ApiServer();

  common::Result<void> start();
  common::Result<void> stop();
  common::Result<void> wait();

  bool is_running() const;

 private:
  int port_;
  std::string bind_address_;
  std::atomic<bool> running_{false};

  std::shared_ptr<SensorController> sensor_controller_;
  std::shared_ptr<AlarmController> alarm_controller_;

  common::Result<void> setup_routes();
};

}  // namespace api
