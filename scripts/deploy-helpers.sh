#!/bin/bash
# Helper functions and shortcuts for deployment workflow

# Configuration
PROJECT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
BOARD_TTY="${BOARD_TTY:-/dev/ttyUSB0}"
BOARD_BAUD="${BOARD_BAUD:-115200}"
BOARD_IP="${BOARD_IP:-192.168.1.100}"
BUILD_DIR="${PROJECT_DIR}/build-arm"
BINARY="${BUILD_DIR}/bin/monitoring-control-system"
DEPLOY_SCRIPT="${PROJECT_DIR}/scripts/deploy-to-board.py"

# Colors for output
RED='\033[0;31m'
GREEN='\033[0;32m'
YELLOW='\033[1;33m'
NC='\033[0m' # No Color

# Helper functions
log_info() {
    echo -e "${GREEN}[INFO]${NC} $*"
}

log_warn() {
    echo -e "${YELLOW}[WARN]${NC} $*"
}

log_error() {
    echo -e "${RED}[ERROR]${NC} $*"
}

# 1. Build for target
build_for_target() {
    log_info "Building for ARM target..."

    mkdir -p "${BUILD_DIR}"
    cd "${BUILD_DIR}"

    if [ ! -f "CMakeCache.txt" ]; then
        cmake -DCMAKE_BUILD_TYPE=Release \
               -DENABLE_CROSS_COMPILE=ON \
               -DENABLE_TESTS=ON \
               .. || { log_error "CMake configuration failed"; return 1; }
    fi

    make -j"$(nproc)" || { log_error "Build failed"; return 1; }

    if [ -f "${BINARY}" ]; then
        log_info "Build successful: ${BINARY}"
        ls -lh "${BINARY}"
        return 0
    else
        log_error "Binary not found after build"
        return 1
    fi
}

# 2. Strip binary for smaller size
strip_binary() {
    if [ ! -f "${BINARY}" ]; then
        log_error "Binary not found: ${BINARY}"
        return 1
    fi

    log_info "Stripping binary..."
    arm-linux-gnueabihf-strip "${BINARY}" || { log_error "Strip failed"; return 1; }

    log_info "Binary stripped"
    ls -lh "${BINARY}"
}

# 3. Deploy to board
deploy_to_board() {
    local with_service="$1"
    local start_service="$2"

    if [ ! -f "${BINARY}" ]; then
        log_error "Binary not found: ${BINARY}"
        return 1
    fi

    log_info "Deploying to board (${BOARD_TTY} @ ${BOARD_BAUD} baud)..."

    local args=(
        "--tty" "${BOARD_TTY}"
        "--baud" "${BOARD_BAUD}"
        "--binary" "${BINARY}"
        "--config-dir" "${PROJECT_DIR}/config"
        "--web-dir" "${PROJECT_DIR}/web"
    )

    if [ "$with_service" = "true" ]; then
        args+=("--service")
    fi

    if [ "$start_service" = "true" ]; then
        args+=("--start")
    fi

    python3 "${DEPLOY_SCRIPT}" "${args[@]}"
}

# 4. Check board status
check_board_status() {
    log_info "Checking board status..."

    echo "Service status:"
    ssh root@"${BOARD_IP}" "systemctl status monitoring-system.service" || log_warn "Service check failed"

    echo ""
    echo "Service logs (last 20 lines):"
    ssh root@"${BOARD_IP}" "journalctl -u monitoring-system.service -n 20" || log_warn "Log check failed"
}

# 5. View board logs (SSH)
view_board_logs() {
    log_info "Streaming board logs via SSH (Ctrl+C to exit)..."
    ssh root@"${BOARD_IP}" "journalctl -u monitoring-system.service -f"
}

# 5b. View logs via serial
view_logs_serial() {
    local option="${1:-}"
    local tty="${2:-$BOARD_TTY}"
    local baud="${3:-$BOARD_BAUD}"

    log_info "Viewing logs via serial ($tty @ $baud)..."

    if [ -z "$option" ]; then
        python3 "${PROJECT_DIR}/scripts/view-logs-serial.py" --tty "$tty" --baud "$baud"
    else
        python3 "${PROJECT_DIR}/scripts/view-logs-serial.py" --tty "$tty" --baud "$baud" "$option"
    fi
}

# 5c. Stream logs via serial (follow mode)
stream_logs_serial() {
    local tty="${1:-$BOARD_TTY}"
    local baud="${2:-$BOARD_BAUD}"

    log_info "Streaming logs via serial (Ctrl+C to exit)..."
    python3 "${PROJECT_DIR}/scripts/view-logs-serial.py" --tty "$tty" --baud "$baud" --follow
}

# 5d. View error logs
view_error_logs() {
    local method="${1:-serial}"

    if [ "$method" = "ssh" ]; then
        log_info "Viewing ERROR logs via SSH..."
        ssh root@"${BOARD_IP}" "journalctl -u monitoring-system.service | grep ERROR"
    else
        log_info "Viewing ERROR logs via serial..."
        python3 "${PROJECT_DIR}/scripts/view-logs-serial.py" --tty "$BOARD_TTY" --baud "$BOARD_BAUD" --level ERROR
    fi
}

# 5e. View sensor logs
view_sensor_logs() {
    local method="${1:-serial}"

    if [ "$method" = "ssh" ]; then
        log_info "Viewing SENSOR logs via SSH..."
        ssh root@"${BOARD_IP}" "journalctl -u monitoring-system.service | grep -E 'BH1750|sensor|i2c|lux'"
    else
        log_info "Viewing SENSOR logs via serial..."
        python3 "${PROJECT_DIR}/scripts/view-logs-serial.py" --tty "$BOARD_TTY" --baud "$BOARD_BAUD" --sensor
    fi
}

# 5f. Save logs to file
save_logs_to_file() {
    local output_file="${1:-logs_$(date +%Y%m%d_%H%M%S).txt}"
    local tty="${2:-$BOARD_TTY}"
    local baud="${3:-$BOARD_BAUD}"

    log_info "Saving logs to $output_file..."
    python3 "${PROJECT_DIR}/scripts/view-logs-serial.py" --tty "$tty" --baud "$baud" --save "$output_file"
}

# 6. Restart board service
restart_board_service() {
    log_info "Restarting service on board..."
    ssh root@"${BOARD_IP}" "systemctl restart monitoring-system.service"
    sleep 2
    check_board_status
}

# 7. Test board connectivity
test_board_connectivity() {
    log_info "Testing board connectivity..."

    if ping -c 1 "${BOARD_IP}" &> /dev/null; then
        log_info "Board ping successful: ${BOARD_IP}"
    else
        log_warn "Board ping failed: ${BOARD_IP}"
    fi

    if curl -s "http://${BOARD_IP}:8080" > /dev/null; then
        log_info "Web UI accessible: http://${BOARD_IP}:8080"
    else
        log_warn "Web UI not accessible"
    fi
}

# 8. Quick deploy (build + deploy + start)
quick_deploy() {
    log_info "Quick deploy workflow..."

    build_for_target || return 1
    strip_binary || return 1
    deploy_to_board "true" "true" || return 1

    log_info "Quick deploy complete!"
    sleep 2
    check_board_status
}

# 9. Full workflow
full_deploy() {
    log_info "Full deployment workflow..."

    build_for_target || return 1
    strip_binary || return 1
    test_board_connectivity || return 1
    deploy_to_board "true" "true" || return 1
    check_board_status

    log_info "Full deployment complete!"
}

# 10. Stop existing services on board
stop_existing_services() {
    local board_ip="${1:-$BOARD_IP}"

    log_warn "Stopping existing sensor applications on $board_ip..."

    ssh root@"${board_ip}" << 'STOP_EOF'
# Stop all existing services that might use I2C
systemctl stop bh1750-monitor 2>/dev/null || true
systemctl stop sensor-monitor 2>/dev/null || true
systemctl stop bbb-sensor 2>/dev/null || true
systemctl stop sensor-integrated 2>/dev/null || true
systemctl stop monitoring-system 2>/dev/null || true

# Disable from auto-start
systemctl disable bh1750-monitor 2>/dev/null || true
systemctl disable sensor-monitor 2>/dev/null || true
systemctl disable bbb-sensor 2>/dev/null || true
systemctl disable sensor-integrated 2>/dev/null || true
systemctl disable monitoring-system 2>/dev/null || true

# Kill any stray processes
pkill -f bh1750 2>/dev/null || true
pkill -f sensor 2>/dev/null || true

echo "Services stopped"
STOP_EOF

    log_info "Existing services stopped"
}

# 10b. Rollback deployment
rollback_deployment() {
    log_warn "Rolling back deployment from board..."

    ssh root@"${BOARD_IP}" << 'ROLLBACK_EOF'
systemctl stop monitoring-system.service 2>/dev/null
systemctl disable monitoring-system.service 2>/dev/null
rm -rf /opt/monitoring-control
rm -f /etc/systemd/system/monitoring-system.service
systemctl daemon-reload
echo "Rollback complete"
ROLLBACK_EOF

    log_info "Rollback complete"
}

# 11. Test deployed binary via serial (quick)
test_via_serial() {
    local tty="${1:-$BOARD_TTY}"
    local baud="${2:-$BOARD_BAUD}"

    log_info "Testing deployed binary via serial..."
    log_info "Serial port: $tty @ $baud baud"

    bash "${PROJECT_DIR}/scripts/quick-test-serial.sh" "$tty" "$baud"
}

# 11b. Comprehensive test via serial
test_via_serial_full() {
    local tty="${1:-$BOARD_TTY}"
    local baud="${2:-$BOARD_BAUD}"

    log_info "Running comprehensive test via serial..."
    log_info "Serial port: $tty @ $baud baud"

    python3 "${PROJECT_DIR}/scripts/test-via-serial.py" --tty "$tty" --baud "$baud" --verbose
}

# 11c. Test deployed binary (quick) - Network/SSH
test_deployed_binary() {
    local binary_path="${1:-/opt/monitoring-control/bin/monitoring-control-system}"
    local board_ip="${2:-$BOARD_IP}"

    log_info "Testing deployed binary on $board_ip..."
    log_info "Binary path: $binary_path"

    python3 "${PROJECT_DIR}/scripts/quick-test.sh" "$binary_path" "$board_ip"
}

# 12. Test deployed binary (comprehensive)
test_deployed_binary_full() {
    local binary_path="${1:-/opt/monitoring-control/bin/monitoring-control-system}"
    local board_ip="${2:-$BOARD_IP}"

    log_info "Running comprehensive tests on $board_ip..."
    log_info "Binary path: $binary_path"

    python3 "${PROJECT_DIR}/scripts/test-binary.py" "$binary_path" --remote "$board_ip" --verbose
}

# 13. Quick verification after deployment
verify_deployment() {
    local board_ip="${1:-$BOARD_IP}"

    log_info "Quick deployment verification on $board_ip..."

    # Check service is running
    log_info "Service status:"
    ssh root@"${board_ip}" "systemctl is-active monitoring-system.service" && \
        log_info "✓ Service is running" || log_warn "✗ Service is not running"

    # Check binary is executable
    log_info "Binary check:"
    ssh root@"${board_ip}" "test -x /opt/monitoring-control/bin/monitoring-control-system" && \
        log_info "✓ Binary is executable" || log_warn "✗ Binary not found or not executable"

    # Check web UI
    log_info "Web UI check:"
    if ssh root@"${board_ip}" "curl -s -m 2 http://localhost:8080 > /dev/null 2>&1"; then
        log_info "✓ Web UI is responding"
    else
        log_warn "✗ Web UI not responding"
    fi

    # Check config files exist
    log_info "Configuration check:"
    ssh root@"${board_ip}" "test -f /opt/monitoring-control/config/config.yaml" && \
        log_info "✓ Config files present" || log_warn "✗ Config files missing"

    log_info "Verification complete"
}

# Display usage
usage() {
    cat << EOF
Deployment Helper Functions

Usage: source deploy-helpers.sh; <command> [options]

Commands:
  build_for_target          Build monitoring system for ARM target
  strip_binary              Strip debug symbols from binary
  deploy_to_board [svc]     Deploy binary to board (optional: service, start)
  check_board_status        Check board service status and logs
  view_board_logs           Stream board logs via SSH
  view_logs_serial          View logs via serial connection
  stream_logs_serial        Stream logs via serial (follow mode)
  view_error_logs           View only error logs
  view_sensor_logs          View sensor-specific logs
  save_logs_to_file         Save all logs to a file
  restart_board_service     Restart service on board
  verify_deployment         Quick verification after deployment
  test_via_serial           Quick test via serial connection
  test_via_serial_full      Comprehensive test via serial (verbose)
  test_deployed_binary      Quick test of deployed binary (SSH)
  test_deployed_binary_full Comprehensive test of deployed system (SSH)
  test_board_connectivity   Test ping and web UI connectivity
  quick_deploy              Build, strip, deploy, and start (fastest)
  full_deploy               Full workflow with all checks
  stop_existing_services    Stop existing I2C sensor apps (BBB_Sensor_Projet)
  rollback_deployment       Remove deployment from board

Environment Variables:
  BOARD_TTY                 Serial device (default: /dev/ttyUSB0)
  BOARD_BAUD                Serial baud rate (default: 115200)
  BOARD_IP                  Board IP address (default: 192.168.1.100)

Examples:
  source deploy-helpers.sh
  build_for_target
  strip_binary
  deploy_to_board true true

  # Quick deploy workflow
  quick_deploy

  # Full workflow with checks
  full_deploy

  # Monitor board (via SSH)
  check_board_status
  view_board_logs

  # View logs (via serial)
  view_logs_serial
  stream_logs_serial
  view_error_logs
  view_sensor_logs
  save_logs_to_file logs.txt

  # Test deployed binary via serial
  test_via_serial
  test_via_serial_full

  # Test deployed binary via SSH/network
  verify_deployment
  test_deployed_binary
  test_deployed_binary_full

  # Troubleshoot
  test_board_connectivity
  restart_board_service

EOF
}

# If sourced with commands, execute them
if [ $# -gt 0 ]; then
    "$@"
elif [ -z "$BASH_SOURCE" ] || [ "$0" = "${BASH_SOURCE[0]}" ]; then
    usage
fi
