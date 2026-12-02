#!/bin/bash
# Simple script to test the deployed binary on the board

BOARD_IP="${1:-192.168.1.100}"
BINARY_PATH="${2:-/opt/monitoring-control/bin/monitoring-control-system}"
TEST_MODE="${3:-quick}"  # quick or full

PROJECT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
QUICK_TEST="${PROJECT_DIR}/scripts/quick-test.sh"
COMPREHENSIVE_TEST="${PROJECT_DIR}/scripts/test-binary.py"

# Colors
GREEN='\033[0;32m'
RED='\033[0;31m'
YELLOW='\033[1;33m'
BLUE='\033[0;34m'
NC='\033[0m'

log_info() {
    echo -e "${BLUE}[INFO]${NC} $*"
}

log_pass() {
    echo -e "${GREEN}[PASS]${NC} $*"
}

log_fail() {
    echo -e "${RED}[FAIL]${NC} $*"
}

separator() {
    echo -e "${BLUE}$(printf '=%.0s' {1..60})${NC}"
}

# Main
separator
log_info "Testing Deployed Binary"
separator
log_info "Board IP: $BOARD_IP"
log_info "Binary path: $BINARY_PATH"
log_info "Test mode: $TEST_MODE"
echo ""

# Check board connectivity
log_info "Checking board connectivity..."
if ping -c 1 -W 2 "$BOARD_IP" &> /dev/null; then
    log_pass "Board is reachable"
else
    log_fail "Cannot reach board at $BOARD_IP"
    exit 1
fi

# Check SSH access
if ssh -o ConnectTimeout=5 root@"$BOARD_IP" "echo OK" &> /dev/null; then
    log_pass "SSH access available"
else
    log_fail "Cannot access board via SSH"
    exit 1
fi

echo ""

# Run tests
if [ "$TEST_MODE" = "quick" ]; then
    log_info "Running quick test..."
    bash "$QUICK_TEST" "$BINARY_PATH" "$BOARD_IP"
    exit_code=$?
elif [ "$TEST_MODE" = "full" ]; then
    log_info "Running comprehensive test..."
    python3 "$COMPREHENSIVE_TEST" "$BINARY_PATH" --remote "$BOARD_IP" --verbose
    exit_code=$?
else
    log_fail "Unknown test mode: $TEST_MODE (use 'quick' or 'full')"
    exit 1
fi

echo ""
separator
if [ $exit_code -eq 0 ]; then
    log_pass "All tests passed!"
else
    log_fail "Some tests failed"
fi
separator

exit $exit_code
