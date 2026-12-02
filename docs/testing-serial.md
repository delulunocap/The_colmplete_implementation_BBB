# Serial-Based Testing Guide

Test monitoring control system binary via serial connection. This method requires no network setup and works immediately after deployment.

## Prerequisites

- Serial connection to board (USB to TTL adapter)
- PySerial library: `pip install pyserial`
- Access to serial device: `/dev/ttyUSB0`, `/dev/ttyS0`, etc.

## Identify Serial Port

```bash
# List available serial ports
ls -la /dev/tty*

# Common locations:
# /dev/ttyUSB0  - USB adapter (most common)
# /dev/ttyS0    - Built-in serial
```

## Quick Test via Serial

Fastest method - simple bash wrapper:

```bash
# Default: /dev/ttyUSB0 @ 115200 baud
./scripts/quick-test-serial.sh

# Custom serial port
./scripts/quick-test-serial.sh /dev/ttyUSB0

# Custom port and baud rate
./scripts/quick-test-serial.sh /dev/ttyUSB0 115200
```

## Comprehensive Test via Serial

Full diagnostic test with verbose output:

```bash
# Default settings
python3 scripts/test-via-serial.py

# Custom serial port
python3 scripts/test-via-serial.py --tty /dev/ttyUSB0

# Custom baud rate
python3 scripts/test-via-serial.py --tty /dev/ttyUSB0 --baud 115200

# Verbose output (shows details)
python3 scripts/test-via-serial.py --verbose

# Full customization
python3 scripts/test-via-serial.py \
  --tty /dev/ttyUSB0 \
  --baud 230400 \
  --verbose
```

## Using Deployment Helpers

Integrate into deployment workflow:

```bash
source scripts/deploy-helpers.sh

# After deployment, test immediately via serial
test_via_serial

# Or comprehensive test with details
test_via_serial_full

# Example full workflow
mkdir -p build && cd build
cmake -DCMAKE_BUILD_TYPE=Release ..
make -j$(nproc)
cd ..

# Deploy via serial
python3 scripts/deploy-to-board.py --tty /dev/ttyUSB0 --service --start

# Test immediately via serial
test_via_serial
```

## Environment Variables

Configure via environment:

```bash
export BOARD_TTY=/dev/ttyUSB0
export BOARD_BAUD=115200

# Now these work with defaults
./scripts/quick-test-serial.sh
python3 scripts/test-via-serial.py --verbose
```

## Test Coverage

Serial testing validates:

| Test | Purpose |
|------|---------|
| Binary exists | Deployment successful |
| Help output | Binary is executable |
| Version info | Binary versioning works |
| Dependencies | All libs available |
| Startup | No immediate crashes |
| Config files | Settings deployed |
| Web assets | UI files present |
| Service status | systemd service running |
| Running check | Process is active |
| I2C sensor | Hardware detection |
| System resources | Memory/disk available |

## Expected Output

```
============================================================
Serial Binary Test
============================================================
ℹ Serial Port: /dev/ttyUSB0
ℹ Baud Rate: 115200

✓ Serial port available: /dev/ttyUSB0

ℹ Running tests via serial connection...

[INFO] Testing binary existence...
[PASS] ✓ Binary exists and is executable

[INFO] Testing binary help...
[PASS] ✓ Binary help works

[INFO] Testing binary version...
[PASS] ✓ Version check works

[INFO] Checking library dependencies...
[PASS] ✓ All dependencies available

[INFO] Testing binary startup...
[PASS] ✓ Binary starts without crashes

[INFO] Checking configuration files...
[PASS] ✓ Config files present

[INFO] Checking web assets...
[PASS] ✓ Web assets present

[INFO] Checking service status...
[PASS] ✓ Service is running

[INFO] Checking running instance...
[PASS] ✓ Binary is running

[INFO] Testing I2C sensor...
[PASS] ✓ BH1750 sensor found on I2C bus

[INFO] Checking system resources...
✓ Available memory: 450M
✓ Free disk space: 1.2G
[PASS] ✓ System resources checked

============================================================
Test Summary
============================================================
Passed: 11
Failed: 0
[PASS] ✓ All tests passed!
============================================================
```

## Troubleshooting

### Serial Port Not Found

```bash
# Check permissions
ls -la /dev/ttyUSB0

# If permission denied:
sudo chmod 666 /dev/ttyUSB0

# Or add user to dialout group (requires reboot)
sudo usermod -a -G dialout $USER
```

### Connection Timeout

```bash
# Check baud rate is correct
# Default is 115200, but may differ

# Try alternative baud rates
python3 scripts/test-via-serial.py --baud 9600 --verbose
python3 scripts/test-via-serial.py --baud 230400 --verbose
```

### "Not connected" Error

```bash
# Verify board is powered
# Check USB adapter is connected
# Try different USB port
# Check cable quality

# View serial data for diagnostics
miniterm.py /dev/ttyUSB0 115200  # Requires pyserial

# Or
picocom /dev/ttyUSB0 -b 115200   # Requires picocom
```

### Tests Show Sensor Not Found

If `BH1750 sensor not found on I2C bus`:

```bash
# Check via serial
test_via_serial

# Output will show if sensor at 0x23 or 0x5C
# Verify wiring:
# - SDA pin to I2C SDA
# - SCL pin to I2C SCL
# - GND to ground
# - VCC to 3.3V or 5V

# Check I2C bus configuration in config.yaml
cat /opt/monitoring-control/config/config.yaml | grep i2c
```

### Service Not Running

If `Service is not running`:

```bash
# Check service status
ssh root@192.168.1.100 "systemctl status monitoring-system.service"

# Or via serial, start the service
test_via_serial  # Will show status

# Start service manually
ssh root@192.168.1.100 "systemctl start monitoring-system.service"
```

## Serial Testing Workflow

```bash
#!/bin/bash
# Complete serial-based testing workflow

set -e

PROJECT_DIR="$(cd "$(dirname "$0")" && pwd)"
cd "$PROJECT_DIR"

BOARD_TTY="${BOARD_TTY:-/dev/ttyUSB0}"
BOARD_BAUD="${BOARD_BAUD:-115200}"

echo "Serial Testing Workflow"
echo "======================"
echo "Serial Port: $BOARD_TTY"
echo "Baud Rate: $BOARD_BAUD"
echo ""

# Check serial port
if [ ! -c "$BOARD_TTY" ]; then
    echo "ERROR: Serial port not found: $BOARD_TTY"
    echo "Available ports: $(ls /dev/tty* 2>/dev/null)"
    exit 1
fi

echo "✓ Serial port available"
echo ""

# Build
echo "Building..."
mkdir -p build && cd build
cmake -DCMAKE_BUILD_TYPE=Release -DENABLE_TESTS=ON ..
make -j$(nproc)
cd ..

echo "✓ Build complete"
echo ""

# Deploy
echo "Deploying via serial..."
python3 scripts/deploy-to-board.py \
  --tty "$BOARD_TTY" \
  --baud "$BOARD_BAUD" \
  --service \
  --start

echo "✓ Deployment complete"
echo ""

# Wait for service to start
echo "Waiting for service to start..."
sleep 3

# Test
echo "Testing deployed binary..."
./scripts/quick-test-serial.sh "$BOARD_TTY" "$BOARD_BAUD"

echo ""
echo "✓ Workflow complete!"
```

## Performance Tips

### Increase Baud Rate

If available on your hardware, higher baud rates speed up transfers:

```bash
# Test at 230400 baud
python3 scripts/test-via-serial.py --baud 230400

# Configure board for higher baud (if supported)
# Edit board serial settings in config
```

### Reduce Verbosity for Speed

```bash
# Quick test (minimal output)
./scripts/quick-test-serial.sh

# Comprehensive test with details
python3 scripts/test-via-serial.py --verbose
```

### Parallel Workflow

```bash
# While testing on one board, build for another
# In terminal 1:
./scripts/quick-test-serial.sh /dev/ttyUSB0

# In terminal 2:
mkdir -p build2 && cd build2
cmake -DCMAKE_BUILD_TYPE=Release ..
make -j$(nproc)
```

## See Also

- [Testing Guide](./testing.md)
- [Deployment Guide](./deployment.md)
- [Build Guide](./building.md)
- [Quick Start](./quickstart.md)
