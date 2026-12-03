# CMake Toolchain File for BeagleBone Black ARM Cross-Compilation
#
# Target: TI AM3358 (ARM Cortex-A8, ARMv7-A)
# Architecture: 32-bit ARM with hard-float ABI
# OS: Linux (Debian-based minimal)
#
# Usage:
#   cmake -DCMAKE_TOOLCHAIN_FILE=cmake/arm-beaglebone.cmake \
#          -DCMAKE_BUILD_TYPE=Release \
#          ..

cmake_minimum_required(VERSION 3.10)

# Mark this as a cross-compilation
set(CMAKE_SYSTEM_NAME Linux)
set(CMAKE_SYSTEM_PROCESSOR arm)
set(CMAKE_SYSTEM_VERSION 1)

# Specify the cross-compiler executable paths
set(CMAKE_C_COMPILER arm-linux-gnueabihf-gcc)
set(CMAKE_CXX_COMPILER arm-linux-gnueabihf-g++)
set(CMAKE_ASM_COMPILER arm-linux-gnueabihf-gcc)

# Specify ar, ranlib, strip
set(CMAKE_AR arm-linux-gnueabihf-ar)
set(CMAKE_RANLIB arm-linux-gnueabihf-ranlib)
set(CMAKE_STRIP arm-linux-gnueabihf-strip)

# Specify objcopy and objdump for binary manipulation
set(CMAKE_OBJCOPY arm-linux-gnueabihf-objcopy)
set(CMAKE_OBJDUMP arm-linux-gnueabihf-objdump)

################################################################################
# COMPILER FLAGS FOR ARM CORTEX-A8
################################################################################

# Architecture and CPU tuning flags
# -march=armv7-a:    Target ARMv7-A instruction set (Cortex-A8 supports this)
# -mcpu=cortex-a8:   Tune for Cortex-A8 pipeline specifics
# -mfpu=neon:        Enable NEON SIMD unit (256 128-bit registers)
# -mfloat-abi=hard:  Hardware floating-point calling convention
# -O3:               Aggressive optimization (loops, inlining, vectorization)
# -fomit-frame-pointer: Save register on 32-bit ARM
# -ffunction-sections: Better code organization for linking
# -fdata-sections:   Better data organization for linking

set(ARM_CORTEX_A8_FLAGS
    "-march=armv7-a"
    "-mcpu=cortex-a8"
    "-mfpu=neon"
    "-mfloat-abi=hard"
    "-O3"
    "-fomit-frame-pointer"
    "-ffunction-sections"
    "-fdata-sections"
)

# Common flags for C and C++
set(COMMON_FLAGS ${ARM_CORTEX_A8_FLAGS})

# C-specific flags
set(CMAKE_C_FLAGS "${COMMON_FLAGS}")

# C++-specific flags
set(CMAKE_CXX_FLAGS "${COMMON_FLAGS}")

# Linker optimization flags
# -Wl,--gc-sections: Remove unreferenced code sections
# -Wl,-O1: First level linker optimization
# -Wl,--as-needed: Link only needed libraries
set(CMAKE_EXE_LINKER_FLAGS
    "-Wl,--gc-sections"
    "-Wl,-O1"
    "-Wl,--as-needed"
)

# Debug vs Release optimization
if(CMAKE_BUILD_TYPE STREQUAL "Release")
    # Additional optimization for Release builds
    set(CMAKE_C_FLAGS "${CMAKE_C_FLAGS} -DNDEBUG")
    set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -DNDEBUG")
elseif(CMAKE_BUILD_TYPE STREQUAL "Debug")
    # Minimal debug info for minimal OS
    set(CMAKE_C_FLAGS "${CMAKE_C_FLAGS} -g1")
    set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -g1")
endif()

################################################################################
# SYSROOT CONFIGURATION
################################################################################

# Optional: Set sysroot if system dependencies are in a specific location
# Common locations for cross-compile sysroot:
# - /usr/arm-linux-gnueabihf (Debian/Ubuntu)
# - /opt/toolchain/arm-linux-gnueabihf (custom toolchain)
# - Detected automatically by cross-compiler

# Uncomment if you have a custom sysroot:
# set(CMAKE_SYSROOT /usr/arm-linux-gnueabihf)

# Search for libraries and headers in sysroot
set(CMAKE_FIND_ROOT_PATH /usr/arm-linux-gnueabihf)

# Search for programs in host directories
set(CMAKE_FIND_ROOT_PATH_MODE_PROGRAM NEVER)

# Search for libraries in sysroot
set(CMAKE_FIND_ROOT_PATH_MODE_LIBRARY ONLY)

# Search for headers in sysroot
set(CMAKE_FIND_ROOT_PATH_MODE_INCLUDE ONLY)

################################################################################
# PACKAGE CONFIGURATION
################################################################################

# Help pkg-config find cross-compiled packages
set(ENV{PKG_CONFIG_PATH} /usr/arm-linux-gnueabihf/lib/pkgconfig)
set(ENV{PKG_CONFIG_LIBDIR} /usr/arm-linux-gnueabihf/lib/pkgconfig)

################################################################################
# FEATURE DETECTION
################################################################################

# Skip features that don't work in cross-compilation
set(CMAKE_HAVE_THREADS_LIBRARY TRUE)

# ARMv7-A has hardware floating-point support
set(CMAKE_SYSTEM_HAS_FLOAT TRUE)

################################################################################
# BUILD CONFIGURATION FOR MINIMAL OS
################################################################################

# Strip binaries after building (for minimal OS storage)
# Note: Can be overridden with CMAKE_SKIP_RPATH=ON
option(STRIP_BINARIES "Strip binaries for minimal OS" ON)
if(STRIP_BINARIES)
    # Binary will be stripped during deployment package creation
endif()

################################################################################
# PERFORMANCE TUNING FOR SINGLE-CORE CORTEX-A8
################################################################################

# Thread pool size for single-core ARM (1 GHz)
# Default: 2 threads (one for I/O, one for processing)
set(CMAKE_THREAD_PREFER_PTHREAD TRUE)
set(THREADS_PREFER_PTHREAD_FLAG TRUE)

################################################################################
# COMPILER INFORMATION
################################################################################

# This is a 32-bit build
set(CMAKE_SIZEOF_VOID_P 4)

# ARMv7-A, little-endian
set(CMAKE_C_BYTE_ORDER LITTLE_ENDIAN)
set(CMAKE_CXX_BYTE_ORDER LITTLE_ENDIAN)

################################################################################
# VERIFY TOOLCHAIN
################################################################################

# Check if cross-compiler is available
if(NOT CMAKE_C_COMPILER)
    message(FATAL_ERROR "ARM cross-compiler not found!")
endif()

message(STATUS "ARM Cross-Compiler Toolchain Configuration")
message(STATUS "  Compiler: ${CMAKE_C_COMPILER}")
message(STATUS "  Architecture: ARMv7-A (Cortex-A8)")
message(STATUS "  FPU: NEON (vfpv3-d16)")
message(STATUS "  Float ABI: hard")
message(STATUS "  Optimization: O3")
message(STATUS "  Target: TI AM3358 (BeagleBone Black)")
message(STATUS "  Build Type: ${CMAKE_BUILD_TYPE}")

################################################################################
# EXAMPLE: Custom cache variables for project
################################################################################

# Set common build options for minimal OS deployment
set(ENABLE_TESTS OFF CACHE BOOL "Disable tests for embedded build")
set(ENABLE_DISPLAY OFF CACHE BOOL "Disable Qt display for embedded")
set(ENABLE_COVERAGE OFF CACHE BOOL "Disable coverage for embedded")
set(ENABLE_SHARED_LIBS ON CACHE BOOL "Build shared libraries")

message(STATUS "Minimal OS Build Configuration:")
message(STATUS "  Tests: ${ENABLE_TESTS}")
message(STATUS "  Display: ${ENABLE_DISPLAY}")
message(STATUS "  Shared Libraries: ${ENABLE_SHARED_LIBS}")
