#!/bin/bash
################################################################################
# validate-deployment.sh - Validate monitoring-control deployment
#
# Checks:
# 1. SSH connectivity to board
# 2. Application package installed
# 3. Binary file exists and is executable
# 4. Systemd service installed and enabled
# 5. Service is running
# 6. Web API responding on port 8080
# 7. Database is initialized
# 8. Configuration files present
#
# Usage: ./validate-deployment.sh <board-ip>
################################################################################

set -euo pipefail

# Colors
RED='\033[0;31m'
GREEN='\033[0;32m'
YELLOW='\033[1;33m'
BLUE='\033[0;34m'
NC='\033[0m'

PASS_COUNT=0
FAIL_COUNT=0
WARN_COUNT=0

pass() { echo -e "${GREEN}[✓]${NC} $*"; ((PASS_COUNT++)); }
fail() { echo -e "${RED}[✗]${NC} $*"; ((FAIL_COUNT++)); }
warn() { echo -e "${YELLOW}[⚠]${NC} $*"; ((WARN_COUNT++)); }
info() { echo -e "${BLUE}[i]${NC} $*"; }
section() { echo ""; echo -e "${BLUE}╔════════════════════════════════════════════════════════╗${NC}"; echo -e "${BLUE}║${NC} $*"; echo -e "${BLUE}╚════════════════════════════════════════════════════════╝${NC}"; }

BOARD_IP="${1:-}"
BOARD_USER="${BOARD_USER:-root}"
INSTALL_DIR="${INSTALL_DIR:-/opt/monitoring-control}"

if [ -z "$BOARD_IP" ]; then
    echo "Usage: $0 <board-ip>"
    exit 1
fi

section "Deployment Validation - $BOARD_IP"

# Check 1: SSH connectivity
info "Checking SSH connectivity..."
if ssh -o ConnectTimeout=5 -o StrictHostKeyChecking=no "$BOARD_USER@$BOARD_IP" "echo 'SSH OK'" &>/dev/null; then
    pass "SSH connection successful"
else
    fail "Cannot connect via SSH to $BOARD_IP"
    exit 1
fi

# Check 2: Installation directory exists
info "Checking installation directory..."
if ssh -o StrictHostKeyChecking=no "$BOARD_USER@$BOARD_IP" "[ -d $INSTALL_DIR ]"; then
    pass "Installation directory exists: $INSTALL_DIR"
else
    fail "Installation directory not found: $INSTALL_DIR"
fi

# Check 3: Binary file
info "Checking application binary..."
if ssh -o StrictHostKeyChecking=no "$BOARD_USER@$BOARD_IP" "[ -x $INSTALL_DIR/bin/monitoring-control-system ]"; then
    pass "Binary is executable"
    BINARY_INFO=$(ssh -o StrictHostKeyChecking=no "$BOARD_USER@$BOARD_IP" "file $INSTALL_DIR/bin/monitoring-control-system")
    info "  $BINARY_INFO"
else
    fail "Binary not executable or not found"
fi

# Check 4: Systemd service
info "Checking systemd service..."
if ssh -o StrictHostKeyChecking=no "$BOARD_USER@$BOARD_IP" "systemctl list-unit-files monitoring-control.service | grep -q enabled"; then
    pass "Systemd service is enabled"
else
    warn "Systemd service may not be enabled"
fi

# Check 5: Service running
info "Checking if service is running..."
if ssh -o StrictHostKeyChecking=no "$BOARD_USER@$BOARD_IP" "systemctl is-active --quiet monitoring-control"; then
    pass "Service is running"

    # Get PID and resource usage
    PID_INFO=$(ssh -o StrictHostKeyChecking=no "$BOARD_USER@$BOARD_IP" "ps aux | grep -E '[m]onitoring-control-system' | awk '{print \"PID: \" \$2 \" CPU: \" \$3 \"% MEM: \" \$4 \"%\"}'")
    info "  $PID_INFO"
else
    fail "Service is not running"

    # Show last logs
    info "Last service logs:"
    ssh -o StrictHostKeyChecking=no "$BOARD_USER@$BOARD_IP" "journalctl -u monitoring-control -n 5 --no-pager" | sed 's/^/    /'
fi

# Check 6: Configuration files
info "Checking configuration files..."
CONFIG_CHECK=$(ssh -o StrictHostKeyChecking=no "$BOARD_USER@$BOARD_IP" "ls -la /etc/monitoring-control/ 2>/dev/null || echo 'NOT_FOUND'")
if [ "$CONFIG_CHECK" != "NOT_FOUND" ]; then
    pass "Configuration directory exists"
    CONFIG_FILES=$(ssh -o StrictHostKeyChecking=no "$BOARD_USER@$BOARD_IP" "ls /etc/monitoring-control/")
    info "  Files: $CONFIG_FILES"
else
    warn "Configuration directory not found (may be in package)"
fi

# Check 7: Web API connectivity
info "Checking web API on port 8080..."
if ssh -o StrictHostKeyChecking=no "$BOARD_USER@$BOARD_IP" "nc -z localhost 8080 2>/dev/null || timeout 2 curl -s http://localhost:8080/api/health >/dev/null 2>&1"; then
    pass "Web API responding on port 8080"
else
    warn "Web API not responding (service may still be starting)"
fi

# Check 8: Database
info "Checking database..."
if ssh -o StrictHostKeyChecking=no "$BOARD_USER@$BOARD_IP" "[ -f $INSTALL_DIR/data/monitoring.db ] || [ -f /var/lib/monitoring-control/monitoring.db ]"; then
    pass "Database file found"
else
    warn "Database file not found (may be created on first run)"
fi

# Check 9: Disk space
info "Checking disk space..."
DISK_USAGE=$(ssh -o StrictHostKeyChecking=no "$BOARD_USER@$BOARD_IP" "df $INSTALL_DIR | tail -1 | awk '{print \$5}'")
if [ "${DISK_USAGE%\%}" -lt 90 ]; then
    pass "Adequate disk space: $DISK_USAGE used"
else
    warn "Low disk space: $DISK_USAGE used"
fi

# Check 10: Memory
info "Checking available memory..."
MEMORY_INFO=$(ssh -o StrictHostKeyChecking=no "$BOARD_USER@$BOARD_IP" "free -h | grep Mem")
pass "Memory status: $MEMORY_INFO"

# Check 11: Network
info "Checking network connectivity..."
if ssh -o StrictHostKeyChecking=no "$BOARD_USER@$BOARD_IP" "ping -c 1 8.8.8.8 >/dev/null 2>&1"; then
    pass "Internet connectivity available"
else
    warn "No internet connectivity (may be expected in isolated networks)"
fi

# Check 12: Time sync
info "Checking system time..."
BOARD_TIME=$(ssh -o StrictHostKeyChecking=no "$BOARD_USER@$BOARD_IP" "date")
pass "Board time: $BOARD_TIME"

# Summary
section "Validation Summary"
echo ""
echo -e "${GREEN}Passed: ${PASS_COUNT}${NC}"
echo -e "${RED}Failed: ${FAIL_COUNT}${NC}"
echo -e "${YELLOW}Warnings: ${WARN_COUNT}${NC}"
echo ""

if [ $FAIL_COUNT -eq 0 ]; then
    echo -e "${GREEN}✅ DEPLOYMENT VALIDATED - System is operational!${NC}"
    echo ""
    echo "Quick links:"
    echo "  Web Dashboard: http://$BOARD_IP:8080/"
    echo "  SSH Access: ssh root@$BOARD_IP"
    echo "  View Logs: ssh root@$BOARD_IP journalctl -u monitoring-control -f"
    echo ""
    exit 0
elif [ $FAIL_COUNT -gt 0 ]; then
    echo -e "${RED}❌ DEPLOYMENT ISSUES DETECTED${NC}"
    echo ""
    echo "Troubleshooting:"
    echo "  1. Check service status: systemctl status monitoring-control"
    echo "  2. View logs: journalctl -u monitoring-control"
    echo "  3. Restart service: systemctl restart monitoring-control"
    echo ""
    exit 1
else
    echo -e "${YELLOW}⚠️  DEPLOYMENT PARTIALLY VALIDATED (with warnings)${NC}"
    echo ""
    exit 0
fi
