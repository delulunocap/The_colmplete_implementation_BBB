# tests/CMakeLists.txt - Test targets

# Test helpers library
add_library(test_helpers
  test_helpers.cpp
  mock/mock_sensor_driver.cpp
  mock/mock_output_driver.cpp
  mock/mock_hal_factory.cpp
  fixtures/sensor_fixture.cpp
  fixtures/database_fixture.cpp
)
target_include_directories(test_helpers PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(test_helpers common models hal repositories GTest::gtest GTest::gmock)

# Unit tests
add_executable(unit-tests
  unit/test_sensor_manager.cpp
  unit/test_rule_engine.cpp
  unit/test_alarm_service.cpp
  unit/test_control_service.cpp
  unit/test_event_bus.cpp
  unit/test_config_service.cpp
  unit/test_state_manager.cpp
)
target_include_directories(unit-tests PRIVATE ${CMAKE_CURRENT_SOURCE_DIR} ${CMAKE_SOURCE_DIR}/src)
target_link_libraries(unit-tests
  test_helpers common models business services config
  GTest::gtest GTest::gtest_main GTest::gmock
)
set_target_properties(unit-tests PROPERTIES
  RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin
)
gtest_discover_tests(unit-tests)

# Integration tests
add_executable(integration-tests
  integration/test_sensor_polling.cpp
  integration/test_sensor_failure.cpp
  integration/test_alarm_raise.cpp
  integration/test_alarm_acknowledge.cpp
  integration/test_output_control.cpp
  integration/test_rule_execution.cpp
  integration/test_state_transitions.cpp
  integration/test_startup_recovery.cpp
  integration/test_graceful_shutdown.cpp
)
target_include_directories(integration-tests PRIVATE ${CMAKE_CURRENT_SOURCE_DIR} ${CMAKE_SOURCE_DIR}/src)
target_link_libraries(integration-tests
  test_helpers common models business services repositories database config
  GTest::gtest GTest::gtest_main GTest::gmock
)
set_target_properties(integration-tests PROPERTIES
  RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin
)
gtest_discover_tests(integration-tests)

# API contract tests
add_executable(api-tests
  api/test_sensor_api.cpp
  api/test_alarm_api.cpp
  api/test_output_api.cpp
  api/test_rule_api.cpp
  api/test_diagnostics_api.cpp
  api/test_response_format.cpp
)
target_include_directories(api-tests PRIVATE ${CMAKE_CURRENT_SOURCE_DIR} ${CMAKE_SOURCE_DIR}/src)
target_link_libraries(api-tests
  test_helpers api common models services
  GTest::gtest GTest::gtest_main GTest::gmock
)
set_target_properties(api-tests PROPERTIES
  RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin
)
gtest_discover_tests(api-tests)

# System tests (slower, end-to-end)
add_executable(system-tests
  system/test_full_startup.cpp
  system/test_sensor_polling_load.cpp
  system/test_alarm_guarantee.cpp
  system/test_rule_evaluation_latency.cpp
  system/test_ui_synchronization.cpp
  system/test_offline_operation.cpp
  system/test_network_loss.cpp
)
target_include_directories(system-tests PRIVATE ${CMAKE_CURRENT_SOURCE_DIR} ${CMAKE_SOURCE_DIR}/src)
target_link_libraries(system-tests
  test_helpers application common models services repositories database
  GTest::gtest GTest::gtest_main GTest::gmock
)
set_target_properties(system-tests PROPERTIES
  RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin
)
gtest_discover_tests(system-tests TIMEOUT 300)

# Custom targets for test suites
add_custom_target(all-tests DEPENDS unit-tests integration-tests api-tests system-tests)

# Code coverage (if enabled)
if(ENABLE_COVERAGE)
  # Setup coverage for all test targets
  setup_target_for_coverage_gcovr_html(
    NAME coverage
    EXECUTABLE ctest
    DEPENDENCIES unit-tests integration-tests api-tests
  )
endif()
