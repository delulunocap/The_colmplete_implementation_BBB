#!/bin/bash
# Quick test script to verify binary is working

set -e

PROJECT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
BINARY="${1:-$PROJECT_DIR/build/bin/monitoring-control-system}"
REMOTE="${2:-}"

# Colors
GREEN='\033[0;32m'
RED='\033[0;31m'
YELLOW='\033[1;33m'
BLUE='\033[0;34m'
NC='\033[0m'

# Helper functions
pass() {
    echo -e "${GREEN}✓${NC} $*"
}

fail() {
    echo -e "${RED}✗${NC} $*"
}

warn() {
    echo -e "${YELLOW}⚠${NC} $*"
}

info() {
    echo -e "${BLUE}ℹ${NC} $*"
}

separator() {
    echo -e "${BLUE}$(printf '=%.0s' {1..60})${NC}"
}

run_cmd() {
    local cmd="$1"
    local desc="$2"

    if [ -n "$REMOTE" ]; then
        ssh root@"$REMOTE" "$cmd" 2>/dev/null && { pass "$desc"; return 0; } || { fail "$desc"; return 1; }
    else
        eval "$cmd" 2>/dev/null && { pass "$desc"; return 0; } || { fail "$desc"; return 1; }
    fi
}

# Main tests
separator
info "Binary Test Suite"
separator

if [ -n "$REMOTE" ]; then
    info "Testing remote binary on: $REMOTE"
    info "Binary path: $BINARY"
else
    info "Testing local binary: $BINARY"
fi

echo ""

# Test 1: Binary exists
info "Test 1: Checking binary..."
if [ -n "$REMOTE" ]; then
    ssh root@"$REMOTE" "test -x $BINARY" && pass "Binary exists and is executable" || fail "Binary not found or not executable"
else
    test -x "$BINARY" && pass "Binary exists and is executable" || fail "Binary not found or not executable"
fi

# Test 2: Help output
info "Test 2: Testing help output..."
if [ -n "$REMOTE" ]; then
    ssh root@"$REMOTE" "$BINARY --help" 2>&1 | head -5 | grep -qi "usage\|help" && pass "Help output works" || warn "Help output unclear"
else
    "$BINARY" --help 2>&1 | head -5 | grep -qi "usage\|help" && pass "Help output works" || warn "Help output unclear"
fi

# Test 3: Version
info "Test 3: Checking version..."
if [ -n "$REMOTE" ]; then
    ssh root@"$REMOTE" "$BINARY --version" 2>&1 | head -1 && pass "Version check works" || warn "Version check unavailable"
else
    "$BINARY" --version 2>&1 | head -1 && pass "Version check works" || warn "Version check unavailable"
fi

echo ""

# Test 4: Library dependencies
info "Test 4: Checking library dependencies..."
if [ -n "$REMOTE" ]; then
    missing=$(ssh root@"$REMOTE" "ldd $BINARY 2>&1" | grep "not found" | wc -l)
    if [ "$missing" -eq 0 ]; then
        pass "All dependencies available"
    else
        fail "Missing $missing library dependencies"
        ssh root@"$REMOTE" "ldd $BINARY" | grep "not found"
    fi
else
    missing=$(ldd "$BINARY" 2>&1 | grep "not found" | wc -l)
    if [ "$missing" -eq 0 ]; then
        pass "All dependencies available"
    else
        fail "Missing $missing library dependencies"
        ldd "$BINARY" | grep "not found"
    fi
fi

# Test 5: Startup test
info "Test 5: Testing startup..."
if [ -n "$REMOTE" ]; then
    result=$(ssh root@"$REMOTE" "timeout 2 $BINARY 2>&1 || true" | grep -i "segfault\|segmentation" || true)
    if [ -z "$result" ]; then
        pass "Binary starts without crashes"
    else
        fail "Binary crashed: $result"
    fi
else
    if timeout 2 "$BINARY" 2>&1 | grep -qi "segfault\|segmentation"; then
        fail "Binary crashed with segmentation fault"
    else
        pass "Binary starts without crashes"
    fi
fi

echo ""

if [ -n "$REMOTE" ]; then
    # Test 6: System resources
    info "Test 6: Checking system resources..."
    mem=$(ssh root@"$REMOTE" "free -h | grep Mem | awk '{print \$2}'")
    pass "Available memory: $mem"

    # Test 7: Sensor
    info "Test 7: Checking I2C sensor..."
    sensor=$(ssh root@"$REMOTE" "i2cdetect -y 1 2>&1 | grep -E '23|5C' || true")
    if [ -n "$sensor" ]; then
        pass "BH1750 sensor found on I2C bus"
    else
        warn "BH1750 sensor not found - check wiring"
    fi

    # Test 8: Web UI
    info "Test 8: Testing web UI..."
    if ssh root@"$REMOTE" "curl -s -m 2 http://localhost:8080 > /dev/null 2>&1"; then
        pass "Web UI is running"
    else
        warn "Web UI not accessible (application may not be running)"
    fi

    # Test 9: Service status
    info "Test 9: Checking service status..."
    if ssh root@"$REMOTE" "systemctl is-active monitoring-system.service" > /dev/null 2>&1; then
        pass "Service is running"
    else
        warn "Service is not running"
    fi
fi

echo ""
separator
info "Test suite complete!"
separator
