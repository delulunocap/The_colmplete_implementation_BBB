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

# Find Threads (optional, for spdlog)
find_package(Threads QUIET)

# Add stub library directories for cross-compilation (FIRST priority)
# This ensures we use ARM stubs instead of system x86_64 libraries
link_directories(/home/delvin)
if(ENABLE_CROSS_COMPILE)
  # For ARM cross-compile, exclude system library paths
  set(CMAKE_FIND_ROOT_PATH_MODE_LIBRARY ONLY)
endif()

# Find packages
find_package(SQLite3 QUIET)
if(NOT SQLite3_FOUND)
  # Fallback: Create interface library for cross-compilation
  # The linker will find the ARM libraries at link time
  if(NOT TARGET SQLite::SQLite3)
    add_library(SQLite::SQLite3 INTERFACE IMPORTED)
    set_target_properties(SQLite::SQLite3 PROPERTIES
      INTERFACE_LINK_LIBRARIES "sqlite3"
    )
  endif()
else()
  # Alias for consistent naming (some CMake modules create SQLite3::SQLite3, we want SQLite::SQLite3)
  if(NOT TARGET SQLite::SQLite3)
    add_library(SQLite::SQLite3 ALIAS SQLite3::SQLite3)
  endif()
endif()

find_package(yaml-cpp QUIET)
if(NOT yaml-cpp_FOUND)
  # Fallback: Create interface library for yaml-cpp
  if(NOT TARGET yaml-cpp)
    add_library(yaml-cpp INTERFACE IMPORTED)
    set_target_properties(yaml-cpp PROPERTIES
      INTERFACE_LINK_LIBRARIES "yaml-cpp"
    )
  endif()
endif()

# spdlog requires Threads, so only find it if Threads available
if(Threads_FOUND)
  find_package(spdlog QUIET)
else()
  set(spdlog_FOUND FALSE)
endif()

if(NOT spdlog_FOUND)
  # Fallback: Create interface library for spdlog
  if(NOT TARGET spdlog::spdlog)
    add_library(spdlog::spdlog INTERFACE IMPORTED)
    set_target_properties(spdlog::spdlog PROPERTIES
      INTERFACE_INCLUDE_DIRECTORIES "/usr/include"
    )
  endif()
endif()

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

# GoogleTest - fetch if not found
if(ENABLE_TESTS)
  find_package(GTest QUIET)
  find_package(GMock QUIET)

  if(NOT GTEST_FOUND)
    message(STATUS "GoogleTest not found - fetching from source...")
    include(FetchContent)
    FetchContent_Declare(
      googletest
      GIT_REPOSITORY https://github.com/google/googletest.git
      GIT_TAG v1.14.0
      GIT_SHALLOW TRUE
    )
    set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
    FetchContent_MakeAvailable(googletest)
  endif()

  enable_testing()
  if(ENABLE_COVERAGE)
    include(CodeCoverage)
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
