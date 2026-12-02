# Log Viewing Guide

Comprehensive guide for viewing application logs while running on the board.

## Quick Start

### View Last 50 Log Lines
```bash
python3 scripts/view-logs-serial.py --tty /dev/ttyUSB0
```

### Stream Logs in Real-Time
```bash
python3 scripts/view-logs-serial.py --tty /dev/ttyUSB0 --follow
```

### View Only Errors
```bash
python3 scripts/view-logs-serial.py --tty /dev/ttyUSB0 --level ERROR
```

## Using Deployment Helpers

```bash
source scripts/deploy-helpers.sh

# View last logs via serial
view_logs_serial

# Stream logs (follow mode)
stream_logs_serial

# View only errors
view_error_logs

# View sensor logs
view_sensor_logs

# Save logs to file
save_logs_to_file logs.txt
```

## All Log Viewing Methods

### 1. **Quick Bash Wrapper** (Recommended)

```bash
./scripts/view-logs.sh [method] [lines] [options]
```

**Examples:**
```bash
# View last 50 lines via serial
./scripts/view-logs.sh serial

# Stream logs via SSH
./scripts/view-logs.sh ssh follow

# View only errors
./scripts/view-logs.sh serial 100 --level ERROR
```

### 2. **Python Serial Logs** (Full-Featured)

```bash
python3 scripts/view-logs-serial.py [OPTIONS]
```

**Options:**
- `--tty DEVICE` - Serial port (default: /dev/ttyUSB0)
- `--baud RATE` - Baud rate (default: 115200)
- `--follow, -f` - Stream in real-time
- `--level LEVEL` - Filter by level (ERROR, WARN, INFO, DEBUG)
- `--filter TEXT` - Filter by search term
- `--sensor` - Show sensor logs only
- `--status` - Show service status
- `--save FILE` - Save to file

**Examples:**
```bash
# View last 50 lines
python3 scripts/view-logs-serial.py

# Stream logs (like tail -f)
python3 scripts/view-logs-serial.py --follow

# Show only errors
python3 scripts/view-logs-serial.py --level ERROR

# Show only warnings
python3 scripts/view-logs-serial.py --level WARN

# Filter for specific term
python3 scripts/view-logs-serial.py --filter "BH1750"

# Show sensor logs
python3 scripts/view-logs-serial.py --sensor

# Show service status
python3 scripts/view-logs-serial.py --status

# Save all logs
python3 scripts/view-logs-serial.py --save logs.txt

# Verbose mode
python3 scripts/view-logs-serial.py --follow --verbose
```

### 3. **SSH Method** (Requires Network)

```bash
# Stream logs via SSH
ssh root@192.168.1.100 "journalctl -u monitoring-system.service -f"

# View last 50 lines
ssh root@192.168.1.100 "journalctl -u monitoring-system.service -n 50"

# View only errors
ssh root@192.168.1.100 "journalctl -u monitoring-system.service | grep ERROR"

# View sensor logs
ssh root@192.168.1.100 "journalctl -u monitoring-system.service | grep BH1750"
```

## Log Output Examples

### Example 1: Sensor Initialization
```
[INFO] BH1750 driver created: bus=1 addr=0x23
[INFO] Testing sensor availability...
[INFO] BH1750 sensor initialized successfully
```

### Example 2: Sensor Reading
```
[INFO] Reading light intensity
[INFO] Light intensity: 450.50 lux
[DEBUG] Raw sensor value: 540
```

### Example 3: Service Status
```
[INFO] monitoring-system.service started
[INFO] BH1750 sensor is online
[INFO] Service health check: HEALTHY
```

### Example 4: Error Logs
```
[ERROR] BH1750 sensor not found on I2C bus
[ERROR] Failed to read sensor: I/O error
[WARN] Sensor read timed out, retrying...
```

## Log Filters and Search

### View All Sensor Events
```bash
python3 scripts/view-logs-serial.py --filter "sensor"
# or
python3 scripts/view-logs-serial.py --filter "BH1750"
# or
python3 scripts/view-logs-serial.py --filter "i2c"
```

### View All Errors
```bash
python3 scripts/view-logs-serial.py --level ERROR
```

### View All Warnings
```bash
python3 scripts/view-logs-serial.py --level WARN
```

### View All Service Events
```bash
python3 scripts/view-logs-serial.py --filter "event="
```

## Real-Time Monitoring

### Stream Logs and Save
```bash
# Terminal 1: Stream logs
python3 scripts/view-logs-serial.py --follow

# Terminal 2: Save logs periodically
watch -n 60 'python3 scripts/view-logs-serial.py --save logs_$(date +%H%M%S).txt'
```

### Monitor with Filtering
```bash
# Watch for errors
python3 scripts/view-logs-serial.py --follow | grep ERROR

# Watch for sensor readings
python3 scripts/view-logs-serial.py --follow | grep "Light intensity"
```

## Saving and Archiving Logs

### Save Current Logs
```bash
python3 scripts/view-logs-serial.py --save logs.txt
```

### Save with Timestamp
```bash
python3 scripts/view-logs-serial.py --save logs_$(date +%Y%m%d_%H%M%S).txt
```

### Save via Helper
```bash
source scripts/deploy-helpers.sh
save_logs_to_file logs.txt
```

## Troubleshooting Log Viewing

### Serial Connection Issues

```bash
# Check serial port
ls -la /dev/ttyUSB0

# Fix permissions
sudo chmod 666 /dev/ttyUSB0

# Try different baud rate
python3 scripts/view-logs-serial.py --baud 230400 --follow
```

### No Logs Appearing

```bash
# Check service is running
source scripts/deploy-helpers.sh
verify_deployment

# Check service status
python3 scripts/view-logs-serial.py --status

# Try SSH if available
ssh root@192.168.1.100 "journalctl -u monitoring-system.service -n 50"
```

### Logs Show Truncated

```bash
# Increase read buffer or use file save
python3 scripts/view-logs-serial.py --save logs_full.txt
cat logs_full.txt | less
```

## Log Retention

Systemd keeps logs in `/var/log/journal/`. Check available space:

```bash
# Via serial
python3 scripts/view-logs-serial.py --status

# Via SSH
ssh root@192.168.1.100 "df -h /var/log"
ssh root@192.168.1.100 "journalctl --disk-usage"
```

## Environment Variables

```bash
# Set board configuration
export BOARD_TTY=/dev/ttyUSB0
export BOARD_BAUD=115200
export BOARD_IP=192.168.1.100

# Now use shorter commands
python3 scripts/view-logs-serial.py --follow
source scripts/deploy-helpers.sh
view_logs_serial --sensor
```

## Complete Workflow Example

```bash
#!/bin/bash
# Monitor application in real-time

PROJECT_DIR="/home/delvin/the_new_project"
cd "$PROJECT_DIR"

echo "Starting application monitoring..."
echo ""
echo "1. Check status"
source scripts/deploy-helpers.sh
verify_deployment
echo ""

echo "2. View recent errors"
view_error_logs serial
echo ""

echo "3. View sensor logs"
view_sensor_logs serial
echo ""

echo "4. Stream logs (Ctrl+C to stop)"
stream_logs_serial /dev/ttyUSB0 115200

# After stopping, save logs
echo "5. Saving logs..."
save_logs_to_file "logs_$(date +%Y%m%d_%H%M%S).txt"
```

## Quick Reference

| Task | Command |
|------|---------|
| View last 50 lines | `python3 scripts/view-logs-serial.py` |
| Stream logs | `python3 scripts/view-logs-serial.py --follow` |
| View errors | `python3 scripts/view-logs-serial.py --level ERROR` |
| View sensor logs | `python3 scripts/view-logs-serial.py --sensor` |
| Save to file | `python3 scripts/view-logs-serial.py --save logs.txt` |
| Using helpers | `source scripts/deploy-helpers.sh` then `view_logs_serial` |
| Via SSH | `ssh root@IP "journalctl -u monitoring-system.service -f"` |

## See Also

- [Deployment Guide](./deployment.md)
- [Testing Guide](./testing-serial.md)
- [Troubleshooting](./STOP_EXISTING_APP.md)
