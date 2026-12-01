#!/bin/bash
# install.sh - Install Monitoring & Control System on target system

set -e

PROJECT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
BUILD_DIR="${PROJECT_DIR}/build"

if [ ! -d "$BUILD_DIR" ]; then
  echo "❌ Build directory not found. Run build.sh first."
  exit 1
fi

echo "📦 Installing Monitoring & Control System..."

# Check for root
if [ "$EUID" -ne 0 ]; then
  echo "❌ This script must be run as root (use sudo)"
  exit 1
fi

# Create system user (if not exists)
if ! id -u monitoring >/dev/null 2>&1; then
  echo "👤 Creating 'monitoring' system user..."
  useradd -r -s /bin/false -d /var/lib/monitoring-control monitoring
fi

# Create directories
echo "📁 Creating directories..."
mkdir -p /opt/monitoring-control/bin
mkdir -p /opt/monitoring-control/web
mkdir -p /etc/monitoring-control
mkdir -p /var/lib/monitoring-control
mkdir -p /var/log/monitoring-control

# Install binary
echo "📄 Installing binary..."
cp "$BUILD_DIR/bin/monitoring-control-system" /opt/monitoring-control/bin/
chmod +x /opt/monitoring-control/bin/monitoring-control-system

# Install configuration
echo "⚙️  Installing configuration..."
cp "$PROJECT_DIR/config/config.yaml" /etc/monitoring-control/
cp "$PROJECT_DIR/config/strings.en.json" /etc/monitoring-control/

# Install web UI
echo "🌐 Installing web UI..."
cp -r "$PROJECT_DIR/web"/* /opt/monitoring-control/web/ 2>/dev/null || true

# Initialize database
echo "🗄️  Initializing database..."
sqlite3 /var/lib/monitoring-control/system.db < "$PROJECT_DIR/sql/001_initial.sql"

# Set permissions
echo "🔐 Setting permissions..."
chown -R monitoring:monitoring /opt/monitoring-control
chown -R monitoring:monitoring /var/lib/monitoring-control
chown -R monitoring:monitoring /var/log/monitoring-control
chown -R root:root /etc/monitoring-control
chmod 755 /opt/monitoring-control/bin/monitoring-control-system
chmod 644 /etc/monitoring-control/*.yaml
chmod 644 /etc/monitoring-control/*.json

# Install systemd service
echo "🚀 Installing systemd service..."
cp "$PROJECT_DIR/scripts/monitoring-control.service" /etc/systemd/system/
systemctl daemon-reload
systemctl enable monitoring-control.service

echo ""
echo "✅ Installation complete!"
echo ""
echo "To start the service:"
echo "  sudo systemctl start monitoring-control"
echo ""
echo "To view logs:"
echo "  sudo journalctl -u monitoring-control -f"
echo ""
echo "Web UI: http://localhost:8080"
echo "Database: /var/lib/monitoring-control/system.db"
echo "Config: /etc/monitoring-control/config.yaml"
echo "Logs: /var/log/monitoring-control/"
