#!/bin/bash
# test.sh - Run all tests

set -e

PROJECT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
BUILD_DIR="${PROJECT_DIR}/build"

if [ ! -d "$BUILD_DIR" ]; then
  echo "❌ Build directory not found. Run build.sh first."
  exit 1
fi

cd "$BUILD_DIR"

echo "🧪 Running Unit Tests..."
make unit-tests 2>&1 || true
./bin/unit-tests --gtest_print_time=1

echo ""
echo "🧪 Running Integration Tests..."
make integration-tests 2>&1 || true
./bin/integration-tests --gtest_print_time=1

echo ""
echo "🧪 Running API Contract Tests..."
make api-tests 2>&1 || true
./bin/api-tests --gtest_print_time=1

echo ""
echo "✅ All tests complete!"
