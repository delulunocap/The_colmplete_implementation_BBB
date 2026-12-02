# Minimal System Support (No systemd/journalctl)

Guide for deploying and monitoring on minimal Linux systems without systemd.

## Problem

```
journalctl: not found
```

This indicates your board is running a minimal Linux distribution (like BusyBox, Alpine, or Buildroot) without systemd.

## Solution

We provide multiple ways to view logs on minimal systems.

## Step 1: Check Logging System Availability

First, determine what logging capabilities are available:

```bash
python3 scripts/check-logging-system.py --tty /dev/ttyUSB0
```

This will check for:
- ✓ systemd/journalctl
- ✓ syslog (rsyslog, syslog-ng)
- ✓ dmesg
- ✓ Log files
- ✓ Running process

## Step 2: View Logs on Minimal System

### Option 1: File-Based Logging (Recommended)

If application writes logs to files:

```bash
python3 scripts/view-logs-minimal.py --tty /dev/ttyUSB0
```

Checks these locations:
- `/opt/monitoring-control/logs/application.log`
- `/tmp/monitoring.log`
- `/var/log/monitoring-system.log`

### Option 2: Capture Live Output

Capture output directly from serial for 30 seconds:

```bash
python3 scripts/view-logs-minimal.py --tty /dev/ttyUSB0 --capture 30
```

### Option 3: Kernel Logs (dmesg)

View kernel logs via dmesg:

```bash
python3 scripts/view-logs-minimal.py --tty /dev/ttyUSB0 --dmesg
```

### Option 4: All Available Logs

View everything available:

```bash
python3 scripts/view-logs-minimal.py --tty /dev/ttyUSB0 --all
```

## Configure Logging for Minimal System

### 1. Set Up File-Based Logging

Create log directory:
```bash
ssh root@192.168.1.100 "mkdir -p /opt/monitoring-control/logs"
ssh root@192.168.1.100 "chmod 777 /opt/monitoring-control/logs"
```

### 2. Redirect Application Output to File

Start application with output redirection:

```bash
# Manual start with logging
/opt/monitoring-control/bin/monitoring-control-system > /tmp/monitoring.log 2>&1 &

# Or with file rotation
/opt/monitoring-control/bin/monitoring-control-system >> /opt/monitoring-control/logs/application.log 2>&1 &
```

### 3. Create Init Script for Automatic Logging

Create `/etc/init.d/monitoring-control`:

```bash
#!/bin/sh
### BEGIN INIT INFO
# Provides:          monitoring-control
# Required-Start:    $local_fs
# Required-Stop:     $local_fs
# Default-Start:     2 3 4 5
# Default-Stop:      0 1 6
# Description:       Monitoring Control System
### END INIT INFO

DAEMON="/opt/monitoring-control/bin/monitoring-control-system"
LOG_FILE="/opt/monitoring-control/logs/application.log"
PID_FILE="/var/run/monitoring-control.pid"

start() {
    mkdir -p /opt/monitoring-control/logs
    echo "Starting monitoring system..."
    $DAEMON >> $LOG_FILE 2>&1 &
    echo $! > $PID_FILE
}

stop() {
    echo "Stopping monitoring system..."
    kill $(cat $PID_FILE) 2>/dev/null
    rm -f $PID_FILE
}

case "$1" in
    start)
        start
        ;;
    stop)
        stop
        ;;
    restart)
        stop
        start
        ;;
    *)
        echo "Usage: $0 {start|stop|restart}"
        exit 1
        ;;
esac
```

Enable it:
```bash
chmod +x /etc/init.d/monitoring-control
update-rc.d monitoring-control defaults  # Debian/Ubuntu
# or
chkconfig monitoring-control on           # RedHat/CentOS
# or
rc-service monitoring-control start       # OpenRC (Alpine)
```

### 4. Use Screen/Tmux to Capture Output

Attach to running session:

```bash
# Start with screen
ssh root@192.168.1.100 "screen -S monitoring -d -m /opt/monitoring-control/bin/monitoring-control-system"

# View logs
ssh root@192.168.1.100 "screen -S monitoring -X hardcopy /tmp/monitoring_screen.log"
cat /tmp/monitoring_screen.log
```

## View Logs with Different Methods

### Real-Time Serial Capture

Watch output as it happens:

```bash
python3 scripts/view-logs-minimal.py --tty /dev/ttyUSB0 --capture 60
```

### File Tail on Minimal System

If SSH available:

```bash
ssh root@192.168.1.100 "tail -f /opt/monitoring-control/logs/application.log"
```

### dmesg for Kernel Messages

```bash
ssh root@192.168.1.100 "dmesg | grep monitoring"
ssh root@192.168.1.100 "dmesg | tail -50"
```

## Troubleshooting

### No Logs Appearing

```bash
# 1. Check if process is running
python3 scripts/view-logs-minimal.py --tty /dev/ttyUSB0 --process

# 2. Check if application writes to stderr
python3 scripts/view-logs-minimal.py --tty /dev/ttyUSB0 --capture 10

# 3. Check kernel messages
python3 scripts/view-logs-minimal.py --tty /dev/ttyUSB0 --dmesg

# 4. Check for syslog
python3 scripts/view-logs-minimal.py --tty /dev/ttyUSB0 --syslog
```

### Application Crashes Without Output

Add logging before crash:

```bash
# Run with stderr capture
/opt/monitoring-control/bin/monitoring-control-system 2>&1 | tee /tmp/crash.log
```

### Check Sensor I2C Issues

```bash
# Via SSH
ssh root@192.168.1.100 "i2cdetect -y 1"
ssh root@192.168.1.100 "dmesg | grep i2c"
ssh root@192.168.1.100 "dmesg | grep BH1750"
```

## Alternative: Enable Syslog

If your system has syslog installed:

```bash
# Start syslog daemon
ssh root@192.168.1.100 "/etc/init.d/syslog start"

# View logs
ssh root@192.168.1.100 "tail -f /var/log/messages"
```

## Recommended Setup for Minimal Systems

**Best Practice Workflow:**

```bash
#!/bin/bash
# 1. Check what's available
python3 scripts/check-logging-system.py --tty /dev/ttyUSB0

# 2. Set up file logging
ssh root@192.168.1.100 "mkdir -p /opt/monitoring-control/logs"

# 3. Deploy with file output
python3 scripts/deploy-to-board.py --tty /dev/ttyUSB0 --service --start

# 4. Check process
python3 scripts/view-logs-minimal.py --tty /dev/ttyUSB0 --process

# 5. View logs
python3 scripts/view-logs-minimal.py --tty /dev/ttyUSB0

# 6. Monitor in real-time
python3 scripts/view-logs-minimal.py --tty /dev/ttyUSB0 --capture 120
```

## Working with Minimal OS Examples

### Alpine Linux (musl, BusyBox)

```bash
# Install OpenRC service
ssh root@board "cat > /etc/init.d/monitoring-control << 'EOF'
#!/sbin/openrc-run

description="Monitoring Control System"
command="/opt/monitoring-control/bin/monitoring-control-system"
command_background=true
pidfile="/var/run/monitoring-control.pid"
logfile="/opt/monitoring-control/logs/application.log"

start() {
    mkdir -p /opt/monitoring-control/logs
    ebegin "Starting $description"
    start-stop-daemon --start --exec $command \
        --pidfile $pidfile \
        --stdout $logfile --stderr $logfile
    eend $?
}
EOF
chmod +x /etc/init.d/monitoring-control"

# Enable it
ssh root@board "rc-update add monitoring-control"

# View logs
ssh root@board "tail -f /opt/monitoring-control/logs/application.log"
```

### BusyBox Systems

```bash
# Simple rc.local approach
ssh root@board "echo '/opt/monitoring-control/bin/monitoring-control-system >> /tmp/app.log 2>&1 &' >> /etc/rc.local"

# View logs
ssh root@board "tail -f /tmp/app.log"
```

### Buildroot

```bash
# Add startup script to /etc/init.d
ssh root@board "mkdir -p /etc/init.d"
ssh root@board "cat > /etc/init.d/S99monitoring << 'EOF'
#!/bin/sh
mkdir -p /opt/monitoring-control/logs
/opt/monitoring-control/bin/monitoring-control-system >> /opt/monitoring-control/logs/application.log 2>&1 &
EOF
chmod +x /etc/init.d/S99monitoring"
```

## See Also

- [LOG_VIEWING.md](./LOG_VIEWING.md) - Full systemd logging guide
- [Deployment Guide](./deployment.md)
- [Testing Guide](./testing-serial.md)
