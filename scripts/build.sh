#!/bin/bash
# build.sh - Build the Monitoring & Control System

set -e  # Exit on error

PROJECT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
BUILD_DIR="${PROJECT_DIR}/build"

echo "🔨 Building Monitoring & Control System..."
echo "Project: $PROJECT_DIR"
echo "Build Dir: $BUILD_DIR"

# Create build directory
mkdir -p "$BUILD_DIR"
cd "$BUILD_DIR"

# Configure with CMake
echo "📋 Configuring with CMake..."
cmake -DCMAKE_BUILD_TYPE=Release -DENABLE_TESTS=ON "$PROJECT_DIR"

# Build
echo "🔨 Compiling..."
make -j$(nproc)

echo "✅ Build complete!"
echo "Binaries in: $BUILD_DIR/bin/"
echo "Run tests: cd $BUILD_DIR && make test"
echo "Run app: $BUILD_DIR/bin/monitoring-control-system"
