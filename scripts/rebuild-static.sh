#!/bin/bash
# Rebuild binary with static linking for minimal systems
# This script rebuilds the entire application with all libraries statically linked

set -e

PROJECT_DIR="/home/delvin/the_new_project"
BUILD_DIR="$PROJECT_DIR/build-beaglebone-static"

echo "=========================================="
echo "Building ARM Binary (Static Linking)"
echo "=========================================="
echo ""

# Step 1: Clean old build
echo "[1/4] Cleaning old build..."
rm -rf "$BUILD_DIR"
mkdir -p "$BUILD_DIR"
cd "$BUILD_DIR"

echo "✓ Build directory prepared"
echo ""

# Step 2: Configure with CMake
echo "[2/4] Configuring with CMake..."
echo "  Flags:"
echo "    - Cross-compile: ON"
echo "    - Build type: Release"
echo "    - Static linking: ON"
echo ""

cmake -DCMAKE_BUILD_TYPE=Release \
  -DENABLE_CROSS_COMPILE=ON \
  -DENABLE_TESTS=OFF \
  -DCMAKE_EXE_LINKER_FLAGS='-static-libgcc -static-libstdc++' \
  .. 2>&1 | tail -20

echo ""
echo "✓ CMake configuration complete"
echo ""

# Step 3: Build
echo "[3/4] Building (this may take 2-5 minutes)..."
echo ""

make -j1

BINARY="$BUILD_DIR/bin/monitoring-control-system"

if [ -f "$BINARY" ]; then
    SIZE=$(ls -lh "$BINARY" | awk '{print $5}')
    echo ""
    echo "✓ Build successful!"
    echo "  Binary: $BINARY"
    echo "  Size: $SIZE"
else
    echo ""
    echo "✗ Build failed - binary not found"
    exit 1
fi

echo ""
echo "=========================================="
echo "Deployment"
echo "=========================================="
echo ""

# Step 4: Deploy to board
echo "[4/4] Deploying to BeagleBone..."
cd "$PROJECT_DIR"

python3 scripts/deploy-minimal.py --test

echo ""
echo "=========================================="
echo "Verification"
echo "=========================================="
echo ""

echo "Checking binary on board..."
sleep 2

python3 scripts/diagnose-binary.py

echo ""
echo "=========================================="
echo "✓ REBUILD COMPLETE!"
echo "=========================================="
echo ""
echo "Next steps:"
echo "  1. Read database values:"
echo "     python3 scripts/read-database.py"
echo ""
echo "  2. Or use interactive mode:"
echo "     python3 scripts/read-database.py --interactive"
echo ""
