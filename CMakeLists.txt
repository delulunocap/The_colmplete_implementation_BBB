cmake_minimum_required(VERSION 3.20)
project(MonitoringControlSystem CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -fPIC")

# Options
option(ENABLE_TESTS "Enable testing" ON)
option(ENABLE_COVERAGE "Enable code coverage" OFF)
option(ENABLE_CROSS_COMPILE "Enable BeagleBone cross-compilation" OFF)

# Cross-compilation toolchain for BeagleBone
if(ENABLE_CROSS_COMPILE)
  include(${CMAKE_SOURCE_DIR}/cmake/beaglebone-armhf.cmake)
endif()

# Include CMake modules
list(APPEND CMAKE_MODULE_PATH "${CMAKE_SOURCE_DIR}/cmake")
include(CompilerWarnings)

# Find packages
find_package(SQLite3 REQUIRED)
find_package(yaml-cpp QUIET)
find_package(spdlog QUIET)
find_package(nlohmann_json QUIET)

# For nlohmann_json, use as header-only if find_package fails
if(NOT nlohmann_json_FOUND)
  if(EXISTS "/usr/include/nlohmann/json.hpp")
    add_library(nlohmann_json INTERFACE)
    target_include_directories(nlohmann_json INTERFACE /usr/include)
  elseif(EXISTS "/usr/local/include/nlohmann/json.hpp")
    add_library(nlohmann_json INTERFACE)
    target_include_directories(nlohmann_json INTERFACE /usr/local/include)
  endif()
endif()

find_package(Qt6 COMPONENTS Core Gui Widgets QUIET)

# Crow is header-only
include_directories(${CMAKE_SOURCE_DIR}/third_party/crow/include)

# GoogleTest
if(ENABLE_TESTS)
  find_package(GTest QUIET)
  find_package(GMock QUIET)
  if(GTEST_FOUND)
    enable_testing()
    if(ENABLE_COVERAGE)
      include(CodeCoverage)
    endif()
  else()
    message(STATUS "GoogleTest not found - tests disabled")
    set(ENABLE_TESTS OFF)
  endif()
endif()

# Subdirectories
add_subdirectory(src)
if(ENABLE_TESTS)
  add_subdirectory(tests)
endif()

# Install targets
install(TARGETS monitoring-control-system DESTINATION bin)
install(FILES config/config.yaml DESTINATION /etc/monitoring-control)
install(FILES config/strings.en.json DESTINATION /etc/monitoring-control)
install(FILES scripts/monitoring-control.service DESTINATION /etc/systemd/system)
install(DIRECTORY web/ DESTINATION /opt/monitoring-control/web)
