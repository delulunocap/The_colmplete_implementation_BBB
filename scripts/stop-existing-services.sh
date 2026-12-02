#!/bin/bash
# Stop existing I2C sensor applications to free up the bus

BOARD_TTY="${1:-/dev/ttyUSB0}"
BOARD_BAUD="${2:-115200}"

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

separator
log_info "Stopping Existing Services"
separator
log_info "Serial Port: $BOARD_TTY"
log_info "Baud Rate: $BOARD_BAUD"
echo ""

# Check serial port exists
if [ ! -c "$BOARD_TTY" ]; then
    log_fail "Serial port not found: $BOARD_TTY"
    log_info "Available ports: $(ls /dev/tty* 2>/dev/null | grep -E 'USB|S[0-9]')"
    exit 1
fi

log_pass "Serial port available"
echo ""

log_info "Commands to execute on board via serial:"
echo ""

# Create the commands to run
cat > /tmp/stop-commands.txt << 'STOP_EOF'
echo "Checking for running services..."
systemctl list-units --type=service --state=running | grep -E "bh1750|sensor|monitoring|bbb" || echo "No matching services"

echo ""
echo "Stopping services..."
systemctl stop bh1750-monitor 2>/dev/null || true
systemctl stop sensor-monitor 2>/dev/null || true
systemctl stop bbb-sensor 2>/dev/null || true
systemctl stop sensor-integrated 2>/dev/null || true
systemctl stop monitoring-system 2>/dev/null || true

echo ""
echo "Disabling from auto-start..."
systemctl disable bh1750-monitor 2>/dev/null || true
systemctl disable sensor-monitor 2>/dev/null || true
systemctl disable bbb-sensor 2>/dev/null || true
systemctl disable sensor-integrated 2>/dev/null || true
systemctl disable monitoring-system 2>/dev/null || true

echo ""
echo "Killing stray processes..."
pkill -f bh1750 || true
pkill -f bh1750 || true
pkill -f sensor || true

echo ""
echo "Verifying I2C bus is free..."
i2cdetect -y 1 2>/dev/null | grep "23\|5C" || echo "I2C bus appears clear"

echo ""
echo "SERVICES STOPPED - Ready for new deployment"
STOP_EOF

# Display instructions
echo "1. Copy these commands to run on the board:"
echo ""
echo "------- START COPY HERE -------"
cat /tmp/stop-commands.txt
echo "------- END COPY HERE ---------"
echo ""

echo "2. Run these commands manually via serial, then:"
echo ""
log_info "Quick verification via serial:"
echo "   python3 scripts/test-via-serial.py --verbose"
echo ""
log_info "Deploy new monitoring system:"
echo "   python3 scripts/deploy-to-board.py --tty $BOARD_TTY --service --start"
echo ""
log_info "Test new application:"
echo "   ./scripts/quick-test-serial.sh $BOARD_TTY $BOARD_BAUD"
echo ""

separator
