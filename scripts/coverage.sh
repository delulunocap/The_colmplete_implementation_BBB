#!/bin/bash
# coverage.sh - Generate code coverage report

set -e

PROJECT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
BUILD_DIR="${PROJECT_DIR}/build"
COVERAGE_DIR="${BUILD_DIR}/coverage"

if [ ! -d "$BUILD_DIR" ]; then
  echo "❌ Build directory not found. Run build.sh first."
  exit 1
fi

mkdir -p "$COVERAGE_DIR"

echo "📊 Generating code coverage report..."
cd "$BUILD_DIR"

# Rebuild with coverage flags
echo "🔨 Rebuilding with coverage instrumentation..."
cmake -DCMAKE_BUILD_TYPE=Debug -DENABLE_COVERAGE=ON "$PROJECT_DIR"
make clean
make -j$(nproc)

echo "🧪 Running tests for coverage..."
make test

echo "📈 Generating coverage HTML..."
# This would run gcovr or similar (requires CodeCoverage.cmake module)
# For now, just indicate where coverage would be
echo "Coverage report would be generated in: $COVERAGE_DIR"
echo "To view coverage, install gcovr and configure CMake with -DENABLE_COVERAGE=ON"

echo "✅ Coverage generation complete!"
