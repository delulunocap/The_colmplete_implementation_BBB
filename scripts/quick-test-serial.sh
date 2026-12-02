#!/bin/bash
# Quick test script via serial connection

BOARD_TTY="${1:-/dev/ttyUSB0}"
BOARD_BAUD="${2:-115200}"

PROJECT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
TEST_SCRIPT="${PROJECT_DIR}/scripts/test-via-serial.py"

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

# Main
separator
info "Serial Binary Test"
separator
info "Serial Port: $BOARD_TTY"
info "Baud Rate: $BOARD_BAUD"
echo ""

# Check serial port exists
if [ ! -c "$BOARD_TTY" ]; then
    fail "Serial port not found: $BOARD_TTY"
    fail "List available ports: ls -la /dev/tty*"
    exit 1
fi

pass "Serial port available: $BOARD_TTY"

echo ""
info "Running tests via serial connection..."
echo ""

# Run Python test script
python3 "$TEST_SCRIPT" --tty "$BOARD_TTY" --baud "$BOARD_BAUD"
exit_code=$?

echo ""
separator
if [ $exit_code -eq 0 ]; then
    pass "All tests passed!"
else
    fail "Some tests failed"
fi
separator

exit $exit_code
