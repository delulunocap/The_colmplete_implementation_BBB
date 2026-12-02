# Stop Existing Application

Stop the running I2C sensor application to free up the I2C bus for testing our new monitoring control system.

## Quick Commands to Run

### Via Serial Connection

```bash
# 1. Check running processes
ps aux | grep -E "bh1750|sensor|monitoring|i2c" | grep -v grep

# 2. Check running services
systemctl list-units --type=service --state=running | grep -E "bh1750|sensor|monitoring"

# 3. Stop the service (replace SERVICE_NAME with actual name)
systemctl stop <SERVICE_NAME>

# 4. Disable service from auto-start
systemctl disable <SERVICE_NAME>

# 5. Verify it's stopped
systemctl status <SERVICE_NAME>
ps aux | grep -E "bh1750|sensor|monitoring" | grep -v grep
```

## Via Serial Test Script

Run this command to check what's running:

```bash
python3 scripts/test-via-serial.py --verbose
```

The output will show you:
- Running processes
- I2C devices
- Service status

## Common Applications to Stop

Based on your BBB_Sensor_Projet, look for these:

```bash
# Stop all bh1750 related services
systemctl stop bh1750-monitor 2>/dev/null || true
systemctl stop sensor-monitor 2>/dev/null || true
systemctl stop bbb-sensor 2>/dev/null || true
systemctl stop sensor-integrated 2>/dev/null || true

# Disable them from auto-start
systemctl disable bh1750-monitor 2>/dev/null || true
systemctl disable sensor-monitor 2>/dev/null || true
systemctl disable bbb-sensor 2>/dev/null || true
systemctl disable sensor-integrated 2>/dev/null || true

# Kill any stray processes
pkill -f bh1750 || true
pkill -f sensor || true
pkill -f monitoring || true
```

## Automated Stop via Serial

Use this command to stop and check:

```bash
./scripts/quick-test-serial.sh /dev/ttyUSB0 115200
```

This will show you the current status and tell you what needs to be stopped.

## Full Cleanup Before Testing

```bash
# 1. Check what's running
source scripts/deploy-helpers.sh
test_via_serial_full

# 2. If something is running, stop it via SSH (if available)
ssh root@192.168.1.100 "systemctl stop <SERVICE_NAME>"
ssh root@192.168.1.100 "pkill -f bh1750"

# 3. Or manually via serial - create this script:
# Save as stop-services.sh
#!/bin/bash
systemctl stop bh1750-monitor 2>/dev/null || true
systemctl stop sensor-monitor 2>/dev/null || true
systemctl stop bbb-sensor 2>/dev/null || true
systemctl stop monitoring-system 2>/dev/null || true
pkill -f bh1750 || true
pkill -f sensor || true
sleep 2
echo "Services stopped"
ps aux | grep -E "bh1750|sensor|monitoring" | grep -v grep || echo "No processes found"
```

## Then Deploy Our Application

After stopping the existing app:

```bash
# Deploy our monitoring control system
python3 scripts/deploy-to-board.py \
  --tty /dev/ttyUSB0 \
  --service \
  --start

# Test it
sleep 2
./scripts/quick-test-serial.sh /dev/ttyUSB0 115200
```

## Check I2C Bus Availability

```bash
# Before stopping (will show running app)
i2cdetect -y 1

# After stopping (should show just the BH1750 sensor at 0x23)
i2cdetect -y 1
```

## Verify Our Application Works

```bash
# Test via serial
python3 scripts/test-via-serial.py --verbose

# Should show:
# ✓ Service is running
# ✓ Binary is running
# ✓ BH1750 sensor found on I2C bus
```

## If You Can't Stop It

If the application is preventing I2C access:

```bash
# Try reboot
ssh root@192.168.1.100 "reboot"
# or via serial:
# reboot

# Wait 30 seconds for board to come back online
sleep 30

# Then deploy our application fresh
python3 scripts/deploy-to-board.py --tty /dev/ttyUSB0 --service --start
```
