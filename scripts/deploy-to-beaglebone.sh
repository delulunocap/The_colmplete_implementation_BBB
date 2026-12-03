#!/bin/bash
################################################################################
# deploy-to-beaglebone.sh - Deploy monitoring-control system to BeagleBone
#
# This script:
# 1. Validates deployment package exists
# 2. Transfers package to BeagleBone via SCP
# 3. Extracts and installs on target board
# 4. Configures systemd service
# 5. Starts the application
# 6. Validates deployment was successful
#
# Usage: ./deploy-to-beaglebone.sh <board-ip> [root-password]
#        ./deploy-to-beaglebone.sh 192.168.1.100
################################################################################

set -euo pipefail

# Colors
RED='\033[0;31m'
GREEN='\033[0;32m'
YELLOW='\033[1;33m'
BLUE='\033[0;34m'
NC='\033[0m'

log() { echo -e "${BLUE}[DEPLOY]${NC} $*"; }
success() { echo -e "${GREEN}[✓]${NC} $*"; }
error() { echo -e "${RED}[✗]${NC} $*"; exit 1; }
section() { echo ""; echo -e "${BLUE}╔════════════════════════════════════════════════════════╗${NC}"; echo -e "${BLUE}║${NC} $*"; echo -e "${BLUE}╚════════════════════════════════════════════════════════╝${NC}"; }

# Configuration
BOARD_IP="${1:-}"
BOARD_USER="${BOARD_USER:-root}"
BOARD_PORT="${BOARD_PORT:-22}"
INSTALL_DIR="${INSTALL_DIR:-/opt/monitoring-control}"
PROJECT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
PACKAGE="${PROJECT_DIR}/monitoring-control-beaglebone.tar.gz"

# Validate inputs
if [ -z "$BOARD_IP" ]; then
    error "Usage: $0 <board-ip> [root-password]"
fi

section "BeagleBone Deployment - $BOARD_IP"

# Step 1: Verify deployment package
log "Checking deployment package..."
if [ ! -f "$PACKAGE" ]; then
    error "Deployment package not found: $PACKAGE"
    echo "Build the package first: ./scripts/build-for-beaglebone.sh"
fi
success "Package found: $(ls -lh "$PACKAGE" | awk '{print $9, $5}')"

# Step 2: Test SSH connectivity
log "Testing SSH connection to $BOARD_IP..."
if ! ssh -o ConnectTimeout=5 -o StrictHostKeyChecking=no "$BOARD_USER@$BOARD_IP" "echo 'SSH OK'" &>/dev/null; then
    error "Cannot connect to $BOARD_IP via SSH"
    echo "Ensure:"
    echo "  1. BeagleBone is on network at $BOARD_IP"
    echo "  2. SSH is running: systemctl status ssh"
    echo "  3. Network is configured: ip addr"
fi
success "SSH connection OK"

# Step 3: Transfer package
section "Transferring Package to Board"
log "Copying $PACKAGE to $BOARD_IP:$INSTALL_DIR/..."
if ! scp -o StrictHostKeyChecking=no "$PACKAGE" "$BOARD_USER@$BOARD_IP:$INSTALL_DIR/" 2>/dev/null; then
    log "Creating install directory on board..."
    ssh -o StrictHostKeyChecking=no "$BOARD_USER@$BOARD_IP" "mkdir -p $INSTALL_DIR"

    log "Retrying copy..."
    scp -o StrictHostKeyChecking=no "$PACKAGE" "$BOARD_USER@$BOARD_IP:$INSTALL_DIR/" || error "Failed to copy package"
fi
success "Package transferred"

# Step 4: Extract and install
section "Installing on Board"
log "Extracting package..."
ssh -o StrictHostKeyChecking=no "$BOARD_USER@$BOARD_IP" "cd $INSTALL_DIR && tar -xzf $(basename $PACKAGE)" || error "Failed to extract package"
success "Package extracted to $INSTALL_DIR"

# Step 5: Set permissions
log "Setting permissions..."
ssh -o StrictHostKeyChecking=no "$BOARD_USER@$BOARD_IP" "chmod +x $INSTALL_DIR/bin/monitoring-control-system"
success "Permissions set"

# Step 6: Configure systemd service
log "Installing systemd service..."
SYSTEMD_SERVICE="monitoring-control.service"
ssh -o StrictHostKeyChecking=no "$BOARD_USER@$BOARD_IP" "cat > /tmp/$SYSTEMD_SERVICE << 'EOF'
[Unit]
Description=Monitoring Control System
After=network.target

[Service]
Type=simple
User=root
WorkingDirectory=$INSTALL_DIR
ExecStart=$INSTALL_DIR/bin/monitoring-control-system
Restart=on-failure
RestartSec=10
StandardOutput=journal
StandardError=journal
SyslogIdentifier=monitoring-control

[Install]
WantedBy=multi-user.target
EOF

cp /tmp/$SYSTEMD_SERVICE /etc/systemd/system/
systemctl daemon-reload" || error "Failed to install systemd service"
success "Systemd service installed"

# Step 7: Start service
section "Starting Application"
log "Starting monitoring-control service..."
if ! ssh -o StrictHostKeyChecking=no "$BOARD_USER@$BOARD_IP" "systemctl start monitoring-control"; then
    error "Failed to start monitoring-control service"
fi
success "Service started"

# Step 8: Verify service is running
log "Verifying service status..."
sleep 2
if ssh -o StrictHostKeyChecking=no "$BOARD_USER@$BOARD_IP" "systemctl is-active --quiet monitoring-control"; then
    success "Service is running"
else
    error "Service failed to start"
fi

# Step 9: Enable auto-start
log "Enabling auto-start on boot..."
ssh -o StrictHostKeyChecking=no "$BOARD_USER@$BOARD_IP" "systemctl enable monitoring-control" || log "Warning: Could not enable auto-start"
success "Auto-start configured"

# Step 10: Get application info
section "Application Status"
log "Retrieving application information..."
ssh -o StrictHostKeyChecking=no "$BOARD_USER@$BOARD_IP" "echo '=== Service Status ===' && systemctl status monitoring-control --no-pager && echo '' && echo '=== Recent Logs ===' && journalctl -u monitoring-control -n 10 --no-pager"

# Final summary
section "Deployment Complete ✅"
cat << EOF

Application deployed successfully to BeagleBone!

Install Directory: $INSTALL_DIR
Service Name: monitoring-control
Status: $(ssh -o StrictHostKeyChecking=no "$BOARD_USER@$BOARD_IP" "systemctl is-active monitoring-control")
Auto-start: Enabled

Next Steps:

1. Access Web Dashboard:
   Open browser: http://$BOARD_IP:8080/

2. Monitor Logs:
   ssh root@$BOARD_IP
   journalctl -u monitoring-control -f

3. Check System Status:
   systemctl status monitoring-control

4. Stop/Start Service:
   systemctl stop monitoring-control
   systemctl start monitoring-control

5. View Configuration:
   cat /etc/monitoring-control/config.yaml

For validation: ./scripts/validate-deployment.sh $BOARD_IP
For app testing: ./scripts/test-application.sh $BOARD_IP

EOF

success "Ready to monitor!"
