#!/bin/bash
################################################################################
# setup-arm-build-deps.sh - Install cross-compilation dependencies
#
# This script installs the necessary libraries for ARM cross-compilation.
# It handles both dedicated sysroot setups and development-on-board scenarios.
################################################################################

set -euo pipefail

# Color output
RED='\033[0;31m'
GREEN='\033[0;32m'
YELLOW='\033[1;33m'
BLUE='\033[0;34m'
NC='\033[0m'

log() {
    echo -e "${BLUE}[SETUP]${NC} $*"
}

success() {
    echo -e "${GREEN}[✓]${NC} $*"
}

warn() {
    echo -e "${YELLOW}[⚠]${NC} $*"
}

error() {
    echo -e "${RED}[✗]${NC} $*"
    exit 1
}

section() {
    echo ""
    echo -e "${BLUE}╔════════════════════════════════════════════════════════════════╗${NC}"
    echo -e "${BLUE}║${NC} $*"
    echo -e "${BLUE}╚════════════════════════════════════════════════════════════════╝${NC}"
}

################################################################################
# DETECT SYSTEM AND INSTALL DEPENDENCIES
################################################################################

section "ARM Build Dependencies Setup"

# Detect Linux distribution
if [ -f /etc/os-release ]; then
    . /etc/os-release
    OS_ID=$ID
    OS_VERSION=$VERSION_ID
else
    OS_ID="unknown"
    OS_VERSION="unknown"
fi

log "Detected OS: $OS_ID $OS_VERSION"

# Install cross-compilation development libraries
case $OS_ID in
    debian|ubuntu)
        log "Installing for Debian/Ubuntu..."

        # Update package lists
        log "Updating package lists..."
        sudo apt-get update -qq

        # Install cross-compiler if not already installed
        if ! command -v arm-linux-gnueabihf-gcc &> /dev/null; then
            log "Installing cross-compiler toolchain..."
            sudo apt-get install -y \
                gcc-arm-linux-gnueabihf \
                g++-arm-linux-gnueabihf \
                binutils-arm-linux-gnueabihf
            success "Cross-compiler installed"
        else
            success "Cross-compiler already installed"
        fi

        # Install build essentials
        log "Installing build tools..."
        sudo apt-get install -y \
            build-essential \
            cmake \
            pkg-config
        success "Build tools installed"

        # Install cross-compile development libraries
        log "Installing ARM development libraries..."
        sudo apt-get install -y \
            libsqlite3-dev:armhf 2>/dev/null || true

        # Try to install other ARM libraries
        sudo apt-get install -y \
            libc6-dev:armhf 2>/dev/null || true

        sudo apt-get install -y \
            libyaml-cpp-dev:armhf 2>/dev/null || true

        sudo apt-get install -y \
            libssl-dev:armhf 2>/dev/null || true

        success "Development libraries installed"
        ;;

    fedora|rhel|centos)
        log "Installing for Fedora/RHEL/CentOS..."

        log "Installing cross-compiler toolchain..."
        sudo dnf install -y \
            arm-linux-gnueabihf-gcc \
            arm-linux-gnueabihf-g++ \
            arm-linux-gnueabihf-binutils
        success "Cross-compiler installed"

        log "Installing build tools..."
        sudo dnf install -y \
            cmake \
            make \
            pkg-config
        success "Build tools installed"

        log "Installing development libraries..."
        sudo dnf install -y \
            sqlite-devel \
            yaml-cpp-devel \
            openssl-devel
        success "Development libraries installed"
        ;;

    *)
        warn "Unknown distribution: $OS_ID"
        warn "Please manually install:"
        warn "  - arm-linux-gnueabihf-gcc/g++"
        warn "  - cmake"
        warn "  - libsqlite3-dev (for ARM)"
        warn "  - libyaml-cpp-dev (for ARM)"
        ;;
esac

################################################################################
# VERIFY INSTALLATION
################################################################################

section "Verifying Installation"

# Check cross-compiler
if command -v arm-linux-gnueabihf-gcc &> /dev/null; then
    success "Cross-compiler: $(arm-linux-gnueabihf-gcc --version | head -1)"
else
    error "Cross-compiler not found!"
fi

# Check CMake
if command -v cmake &> /dev/null; then
    success "CMake: $(cmake --version | head -1)"
else
    error "CMake not found!"
fi

# Check pkg-config
if command -v pkg-config &> /dev/null; then
    success "pkg-config installed"
else
    warn "pkg-config not found (optional)"
fi

################################################################################
# FIND LIBRARIES IN SYSROOT
################################################################################

section "Locating Libraries"

# Try to find SQLite3 in common sysroot locations
SYSROOTS=(
    "/usr/arm-linux-gnueabihf"
    "/opt/arm-sysroot"
    "/opt/toolchain/arm-linux-gnueabihf"
)

FOUND_SYSROOT=""
for sysroot in "${SYSROOTS[@]}"; do
    if [ -d "$sysroot" ]; then
        log "Found sysroot: $sysroot"
        FOUND_SYSROOT="$sysroot"
        break
    fi
done

if [ -n "$FOUND_SYSROOT" ]; then
    log "Searching for libraries in: $FOUND_SYSROOT"

    # Check SQLite3
    if find "$FOUND_SYSROOT" -name "libsqlite3.so*" 2>/dev/null | grep -q .; then
        success "SQLite3 found in sysroot"
        SQLITE_PATH=$(find "$FOUND_SYSROOT" -name "libsqlite3.so*" 2>/dev/null | head -1)
        log "  Path: $SQLITE_PATH"
    else
        warn "SQLite3 not found in sysroot"
    fi

    # Check YAML-CPP
    if find "$FOUND_SYSROOT" -name "libyaml-cpp.so*" 2>/dev/null | grep -q .; then
        success "YAML-CPP found in sysroot"
    else
        warn "YAML-CPP not found in sysroot"
    fi
else
    warn "No dedicated sysroot found"
    warn "Will use system libraries for cross-compilation"
fi

################################################################################
# PROVIDE CMAKE WORKAROUND
################################################################################

section "CMake Configuration Options"

cat << 'EOF'

If CMake still can't find libraries, try these options:

Option 1: Set PKG_CONFIG_PATH
  export PKG_CONFIG_PATH=/usr/arm-linux-gnueabihf/lib/pkgconfig
  export PKG_CONFIG_PATH=/usr/lib/arm-linux-gnueabihf/pkgconfig:$PKG_CONFIG_PATH

Option 2: Pass library paths to CMake
  cmake -DCMAKE_TOOLCHAIN_FILE=cmake/arm-beaglebone.cmake \
        -DSQLITE3_INCLUDE_DIR=/usr/arm-linux-gnueabihf/include \
        -DSQLITE3_LIBRARY=/usr/arm-linux-gnueabihf/lib/libsqlite3.so \
        ..

Option 3: Install multilib development packages
  Debian/Ubuntu:
    sudo dpkg --add-architecture armhf
    sudo apt-get update
    sudo apt-get install libsqlite3-dev:armhf libyaml-cpp-dev:armhf

Option 4: Modify CMakeLists.txt for local build
  If developing ON the BeagleBone, use native compiler:
    cmake -DCMAKE_BUILD_TYPE=Release -DENABLE_TESTS=OFF ..

Then try the build again:
  cd /home/delvin/the_new_project
  ./scripts/build-for-beaglebone.sh

EOF

success "Setup complete!"
success "Run your build: ./scripts/build-for-beaglebone.sh"
