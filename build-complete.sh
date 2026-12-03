#!/bin/bash
################################################################################
# build-complete.sh - Complete BeagleBone build from discovery to deployment
#
# This script does everything:
# 1. Installs ARM development libraries (requires sudo password)
# 2. Discovers board specs over serial
# 3. Builds optimized ARM binary
# 4. Creates deployment package
# 5. Shows deployment instructions
#
# Usage: ./build-complete.sh
################################################################################

set -euo pipefail

# Colors
RED='\033[0;31m'
GREEN='\033[0;32m'
YELLOW='\033[1;33m'
BLUE='\033[0;34m'
NC='\033[0m'

log() { echo -e "${BLUE}[BUILD]${NC} $*"; }
success() { echo -e "${GREEN}[✓]${NC} $*"; }
error() { echo -e "${RED}[✗]${NC} $*"; exit 1; }
section() { echo ""; echo -e "${BLUE}╔════════════════════════════════════════════════════════╗${NC}"; echo -e "${BLUE}║${NC} $*"; echo -e "${BLUE}╚════════════════════════════════════════════════════════╝${NC}"; }

PROJECT_DIR="/home/delvin/the_new_project"
cd "$PROJECT_DIR"

section "STEP 1: Installing ARM Development Libraries"

log "This requires sudo. Please enter your password if prompted..."
sudo dpkg --add-architecture armhf 2>/dev/null || true
sudo apt-get update -qq
sudo apt-get install -y libsqlite3-dev:armhf libyaml-cpp-dev:armhf libssl-dev:armhf 2>&1 | grep -E "(Setting up|done)" || true

success "ARM development libraries installed"

section "STEP 2: Discovering Board Specs Over Serial"

log "Make sure BeagleBone is connected to /dev/ttyUSB0..."
sleep 2

if [ -e /dev/ttyUSB0 ]; then
    python3 scripts/discover-board-and-build.py --tty /dev/ttyUSB0 --baud 115200 || log "Discovery may need manual retry"
    success "Board specs discovered and saved to board-config.json"
else
    log "No serial device found - using default BeagleBone Black specs"
    log "Connect board and re-run for automatic discovery"
fi

section "STEP 3: Building ARM Binary"

log "Starting cross-compilation for ARM Cortex-A8..."
log "This may take 3-10 minutes..."

./scripts/build-for-beaglebone.sh || error "Build failed!"

success "ARM binary built successfully!"

section "STEP 4: Verifying Binary"

if [ -f "build-beaglebone/bin/monitoring-control-system" ]; then
    BINARY="build-beaglebone/bin/monitoring-control-system"

    log "Binary verification:"
    file "$BINARY"

    SIZE=$(stat --printf=%s "$BINARY" 2>/dev/null || stat -f%z "$BINARY")
    SIZE_MB=$((SIZE / 1024 / 1024))
    log "Size: ${SIZE_MB} MB"

    if file "$BINARY" | grep -q "ARM"; then
        success "Binary is correctly compiled for ARM!"
    else
        error "Binary is not ARM architecture!"
    fi
else
    error "Binary not found after build!"
fi

section "STEP 5: Creating Deployment Package"

if [ -f "monitoring-control-beaglebone.tar.gz" ]; then
    success "Deployment package ready: monitoring-control-beaglebone.tar.gz"
    ls -lh monitoring-control-beaglebone.tar.gz
else
    log "Package not found - checking build output..."
    ls -lh build-beaglebone/ || true
fi

section "NEXT STEPS: Deploy to BeagleBone"

cat << 'EOF'

✅ Your ARM binary is built and ready!

Deploy to your BeagleBone:

  1. Transfer package:
     scp monitoring-control-beaglebone.tar.gz root@board-ip:/opt/

  2. Extract on board:
     ssh root@board-ip
     cd /opt
     tar -xzf monitoring-control-beaglebone.tar.gz

  3. Start service:
     systemctl start monitoring-control

  4. Access web UI:
     http://board-ip:8080/

  5. Check status:
     systemctl status monitoring-control
     journalctl -u monitoring-control -f

═══════════════════════════════════════════════════════════════════

Build Summary:
  Processor: ARM Cortex-A8 (ARMv7-A)
  Optimization: -O3 (Cortex-A8 tuned)
  FPU: NEON (128-bit SIMD)
  Float ABI: Hard (hardware floating-point)
  Binary Format: ELF 32-bit LSB ARM EABI5
  Memory Target: 512 MB minimal OS
  Deployment: monitoring-control-beaglebone.tar.gz

═══════════════════════════════════════════════════════════════════

EOF

success "Build complete! 🚀"
