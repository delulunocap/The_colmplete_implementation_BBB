# Deployment Guide

## System Requirements

### Hardware
- BeagleBone Black, Green, or X15 (ARM Cortex-A8 or better)
- 512 MB RAM minimum (1 GB recommended for 100+ sensors)
- 2 GB storage for SQLite database (30-day retention)
- GPIO, I2C, SPI interfaces for sensor/output connections
- Optional: 7-10" touchscreen display (capacitive or resistive)

### Software
- Linux kernel 4.4+ (Debian Jessie or later recommended)
- C++20 compatible compiler (g++ 9+)
- CMake 3.12+
- SQLite3 library
- Qt5 development libraries (if local display enabled)
- Crow web framework (included)

### Network
- Ethernet or Wi-Fi connectivity (optional, for remote monitoring)
- Local network only (v1.0 security posture)
- No external internet access required

## Installation Steps

### 1. Prepare BeagleBone

```bash
# SSH into BeagleBone
ssh debian@192.168.7.2

# Update system packages
sudo apt-get update
sudo apt-get upgrade -y

# Install build dependencies
sudo apt-get install -y \
  build-essential cmake git \
  libsqlite3-dev \
  libi2c-dev libi2c0 \
  libboost-dev \
  qtbase5-dev qtbase5-dev-tools \
  systemd systemd-dev
```

### 2. Build Application

```bash
# Clone/checkout repository
cd /home/debian/monitoring-control-system

# Build release binary
mkdir -p build && cd build
cmake -DCMAKE_BUILD_TYPE=Release -DENABLE_CROSS_COMPILE=ON ..
make -j4

# Binary location: build/bin/monitoring-control-system
```

### 3. Create System User

```bash
# Create unprivileged user for daemon
sudo useradd -r -s /bin/false monitoring
sudo mkdir -p /var/lib/monitoring
sudo chown monitoring:monitoring /var/lib/monitoring
```

### 4. Initialize Database

```bash
# Run migrations
sqlite3 /var/lib/monitoring/system.db < sql/001_initial.sql

# Set permissions
sudo chown monitoring:monitoring /var/lib/monitoring/system.db
sudo chmod 600 /var/lib/monitoring/system.db
```

### 5. Configure Application

```bash
# Copy configuration
sudo mkdir -p /etc/monitoring-control
sudo cp config/config.yaml /etc/monitoring-control/
sudo cp config/strings.en.json /etc/monitoring-control/

# Edit configuration
sudo nano /etc/monitoring-control/config.yaml

# Key settings to review:
# - web_port (default 8080)
# - database_path (default /var/lib/monitoring/system.db)
# - polling_interval_ms (default 1000)
# - retention_days (default 30)
```

### 6. Create Systemd Service

```bash
# Create service file
sudo tee /etc/systemd/system/monitoring-control.service > /dev/null <<EOF
[Unit]
Description=Monitoring & Control System
After=network.target

[Service]
Type=simple
User=monitoring
Group=monitoring
WorkingDirectory=/var/lib/monitoring
ExecStart=/home/debian/monitoring-control-system/build/bin/monitoring-control-system
Restart=on-failure
RestartSec=10

[Install]
WantedBy=multi-user.target
EOF

# Enable and start service
sudo systemctl daemon-reload
sudo systemctl enable monitoring-control
sudo systemctl start monitoring-control

# Check status
sudo systemctl status monitoring-control
```

### 7. Test Application

```bash
# Check service is running
curl http://localhost:8080/api/v1/health

# View logs
sudo journalctl -u monitoring-control -f
```

## Configuration

### config.yaml Sections

```yaml
# Web API
web:
  port: 8080
  host: 0.0.0.0
  tls_enabled: false  # Enable for production on untrusted networks

# Database
database:
  path: /var/lib/monitoring/system.db
  backup_path: /var/lib/monitoring/backups/

# Polling & Intervals
polling:
  interval_ms: 1000           # Sensor poll rate
  rule_evaluation_ms: 100     # Rule evaluation rate

# Data Retention
retention:
  readings_days: 30
  alarms_days: 90
  events_days: 60

# Diagnostics
diagnostics:
  health_check_interval_ms: 5000
  cpu_threshold_warning: 80
  cpu_threshold_critical: 95
  memory_threshold_warning_mb: 400
  memory_threshold_critical_mb: 450
```

## Backup & Restore

### Daily Backup

```bash
# Create backup script
sudo tee /etc/cron.daily/monitoring-backup > /dev/null <<'EOF'
#!/bin/bash
BACKUP_DIR="/var/lib/monitoring/backups"
mkdir -p "$BACKUP_DIR"
sqlite3 /var/lib/monitoring/system.db ".backup '$BACKUP_DIR/backup-$(date +%Y%m%d-%H%M%S).db'"
# Keep last 7 backups
find "$BACKUP_DIR" -name "backup-*.db" -mtime +7 -delete
EOF

sudo chmod +x /etc/cron.daily/monitoring-backup
```

### Restore from Backup

```bash
# Stop service
sudo systemctl stop monitoring-control

# Restore database
sudo cp /var/lib/monitoring/backups/backup-YYYYMMDD-HHMMSS.db \
         /var/lib/monitoring/system.db
sudo chown monitoring:monitoring /var/lib/monitoring/system.db

# Start service
sudo systemctl start monitoring-control
```

## Troubleshooting

### Service Won't Start

```bash
# Check logs
sudo journalctl -u monitoring-control -n 50

# Common issues:
# 1. Port 8080 already in use: lsof -i :8080
# 2. Database locked: sqlite3 locks happen with concurrent access
# 3. Permission denied: check /var/lib/monitoring ownership
```

### High CPU Usage

```bash
# Check polling interval and rule count
curl http://localhost:8080/api/v1/diagnostics

# Reduce polling_interval_ms if >80% CPU
# Or disable unused sensors
```

### Database Corruption

```bash
# Verify database
sqlite3 /var/lib/monitoring/system.db "PRAGMA integrity_check;"

# If corrupted, restore from backup
# Then contact support with database file
```

## Performance Tuning

| Setting | Impact | Tuning |
|---------|--------|--------|
| `polling_interval_ms` | Sensor latency vs CPU | ↑ for lower CPU (200-5000ms), ↓ for real-time (100-500ms) |
| `retention_days` | Storage vs history depth | ↓ for limited storage, ↑ for compliance |
| `web_port` | Network isolation | Use firewall rules, not port changes |
| Sensor count | CPU load | 100 sensors @ 1 Hz = ~40-50% CPU on BeagleBone |

## Security Hardening (Pre-Production)

1. **Network Isolation**: Deploy on local LAN only; no port forwarding from internet
2. **TLS/HTTPS**: Enable `tls_enabled: true` and provide certificate (self-signed OK for internal networks)
3. **Firewall**: Restrict port 8080 to authorized users/subnets
4. **Backups**: Encrypt sensitive settings in backups (`/var/lib/monitoring/backups/`)
5. **Audit Logging**: Enable DEBUG level logging for compliance audits

## Support & Monitoring

For production deployments:
- Monitor `/api/v1/diagnostics` endpoint for health status
- Alert on `system_state = "fault"` via external monitoring tool
- Review logs weekly for errors and warnings
- Schedule quarterly database maintenance (VACUUM command)

---

**Last Updated**: 2026-12-01  
**Version**: 1.0.0
