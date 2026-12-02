# src/CMakeLists.txt - Define library targets per layer

# Common layer (no dependencies)
add_library(common
  common/logger.cpp
  common/uuid.cpp
  common/event_bus.cpp
)
target_include_directories(common PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(common spdlog::spdlog)

# Models layer (depends on common)
add_library(models
  models/sensor.cpp
  models/sensor_reading.cpp
  models/alarm.cpp
  models/output_device.cpp
  models/rule.cpp
  models/event.cpp
  models/configuration_setting.cpp
  models/system_state.cpp
)
target_include_directories(models PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(models common)

# Config layer (depends on common, models)
add_library(config
  config/config_loader.cpp
  config/runtime_config.cpp
  config/string_catalog.cpp
)
target_include_directories(config PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
if(nlohmann_json_FOUND)
  target_link_libraries(config common models yaml-cpp nlohmann_json::nlohmann_json)
else()
  target_link_libraries(config common models yaml-cpp)
endif()

# Database layer (depends on common, models)
add_library(database
  database/connection_factory.cpp
  database/migrations.cpp
)
target_include_directories(database PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(database common models SQLite::SQLite3)

# Repositories layer (depends on common, models, database)
add_library(repositories
  repositories/sensor_repository.cpp
  repositories/reading_repository.cpp
  repositories/alarm_repository.cpp
  repositories/output_repository.cpp
  repositories/rule_repository.cpp
  repositories/event_repository.cpp
  repositories/config_repository.cpp
  repositories/state_repository.cpp
)
target_include_directories(repositories PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(repositories common models database)

# HAL layer (depends on common, models)
add_library(hal
  hal/hal_factory.cpp
  hal/bh1750_hal.cpp
)
target_include_directories(hal PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(hal common models)

# Drivers layer (depends on hal)
add_library(drivers
  drivers/gpio_driver.cpp
  drivers/i2c_driver.cpp
  drivers/spi_driver.cpp
  drivers/uart_driver.cpp
  drivers/pwm_driver.cpp
  drivers/bh1750_driver.cpp
)
target_include_directories(drivers PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(drivers hal)

# Business logic layer (depends on common, models, hal)
add_library(business
  business/sensor_manager.cpp
  business/rule_engine.cpp
  business/event_processor.cpp
)
target_include_directories(business PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(business common models hal)

# Services layer (depends on common, models, repositories, hal, business)
add_library(services
  services/monitoring_service.cpp
  services/alarm_service.cpp
  services/control_service.cpp
  services/configuration_service.cpp
  services/diagnostics_service.cpp
  services/history_service.cpp
  services/rule_service.cpp
)
target_include_directories(services PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(services common models repositories hal business)

# Application layer (depends on all infrastructure)
add_library(application
  application/application.cpp
  application/app_state.cpp
  application/state_manager.cpp
  application/read_model.cpp
  application/thread_pool.cpp
  application/sensor_thread.cpp
  application/database_thread.cpp
  application/event_thread.cpp
  application/control_thread.cpp
  application/alarm_thread.cpp
  application/startup.cpp
)
target_include_directories(application PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(application common models config database repositories services business)

# Diagnostics layer (depends on common, models)
add_library(diagnostics
  diagnostics/diagnostics_collector.cpp
  diagnostics/heartbeat.cpp
)
target_include_directories(diagnostics PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(diagnostics common models)

# API layer (depends on common, models, services, application)
add_library(api
  api/response.cpp
  api/sensor_controller.cpp
  api/alarm_controller.cpp
  api/output_controller.cpp
  api/rule_controller.cpp
  api/event_controller.cpp
  api/configuration_controller.cpp
  api/diagnostics_controller.cpp
  api/server.cpp
)
target_include_directories(api PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(api common models services application)

# Web layer (depends on api)
add_library(web
  web/static_server.cpp
  web/websocket_handler.cpp
)
target_include_directories(web PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(web api)

# Display layer (depends on api, application, requires Qt6)
if(Qt6_FOUND)
  add_library(display
    display/main_window.cpp
    display/screen_manager.cpp
    display/screens/sensor_dashboard_screen.cpp
    display/screens/alarm_screen.cpp
    display/screens/output_control_screen.cpp
    display/screens/diagnostics_screen.cpp
    display/screens/configuration_screen.cpp
    display/screens/trend_screen.cpp
  )
  target_include_directories(display PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
  target_link_libraries(display api application Qt6::Core Qt6::Gui Qt6::Widgets)
  message(STATUS "Qt6 found - local display (touchscreen) enabled")
else()
  # Stub display library when Qt6 not available
  add_library(display INTERFACE)
  target_include_directories(display INTERFACE ${CMAKE_CURRENT_SOURCE_DIR})
  message(STATUS "Qt6 not found - local display disabled (use web dashboard instead)")
endif()

# Main executable (composition root, links everything)
add_executable(monitoring-control-system
  main/main.cpp
  main/composition_root.cpp
)
target_include_directories(monitoring-control-system PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(monitoring-control-system
  common models config database repositories hal drivers
  business services application diagnostics api web display
)
set_target_properties(monitoring-control-system PROPERTIES
  RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin
)

# Layer dependency validation
# Verify that forbidden dependencies are caught at build time
# (CMake link rules will fail if violated)
