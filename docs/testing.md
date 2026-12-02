# Testing Guide

Comprehensive guide for testing the monitoring control system binary on local and remote systems.

## Test Deployed Binary via Serial (Recommended)

Test deployed binary directly via serial connection (no network required):

```bash
# Simple one-command test
./scripts/quick-test-serial.sh

# Or with specific serial port
./scripts/quick-test-serial.sh /dev/ttyUSB0 115200

# Or using Python directly
python3 scripts/test-via-serial.py --tty /dev/ttyUSB0 --verbose

# Or using deployment helpers
source scripts/deploy-helpers.sh
test_via_serial
test_via_serial_full  # Comprehensive with verbose output
```

**Advantages:**
- No network setup required
- Direct serial communication
- Works immediately after deployment
- No SSH dependencies

**Tests (via serial):**
- ✓ Binary exists and executable
- ✓ Help and version output
- ✓ Library dependencies
- ✓ Startup without crashes
- ✓ Configuration files present
- ✓ Web assets available
- ✓ Service status
- ✓ Running instance check
- ✓ I2C sensor detection
- ✓ System resources (memory, disk)

## Test Deployed Binary (Network/SSH)

Simple one-command testing of deployed binary via network:

```bash
# Quick test (default)
./scripts/test-deployed.sh

# Quick test with specific board IP
./scripts/test-deployed.sh 192.168.1.100

# Comprehensive test
./scripts/test-deployed.sh 192.168.1.100 /opt/monitoring-control/bin/monitoring-control-system full
```

This script:
1. Checks board connectivity (ping)
2. Verifies SSH access
3. Runs either quick or comprehensive tests
4. Reports pass/fail status

## Using Deployment Helpers

After deployment, use the helper functions to test:

```bash
source scripts/deploy-helpers.sh

# Quick verification
verify_deployment

# Quick test of deployed binary
test_deployed_binary

# Comprehensive test of deployed system
test_deployed_binary_full
```

## Quick Test (Bash)

Simple and fast testing using bash script:

```bash
# Test local binary
./scripts/quick-test.sh ./build/bin/monitoring-control-system

# Test remote binary on board
./scripts/quick-test.sh /opt/monitoring-control/bin/monitoring-control-system 192.168.1.100
```

### What It Tests

- ✓ Binary exists and is executable
- ✓ Help output works
- ✓ Version information available
- ✓ Library dependencies met
- ✓ Startup without crashes
- ✓ (Remote only) System resources
- ✓ (Remote only) I2C sensor connectivity
- ✓ (Remote only) Web UI accessibility
- ✓ (Remote only) Service status

### Output Example

```
✓ Binary exists and is executable
✓ Help output works
✓ Version check works
✓ All dependencies available
✓ Binary starts without crashes

✓ Available memory: 450M
✓ BH1750 sensor found on I2C bus
✓ Web UI is running
✓ Service is running
```

## Comprehensive Test (Python)

Full-featured test suite with detailed diagnostics:

```bash
# Test local binary
python3 scripts/test-binary.py ./build/bin/monitoring-control-system

# Test remote binary with verbose output
python3 scripts/test-binary.py \
  /opt/monitoring-control/bin/monitoring-control-system \
  --remote 192.168.1.100 \
  --verbose
```

### Test Categories

#### 1. Core Tests
- Binary existence and permissions
- Help and version output
- Library dependencies

#### 2. Execution Tests
- Startup and runtime behavior
- Configuration file availability
- No segmentation faults

#### 3. Connectivity Tests (Remote Only)
- System resources (memory, disk)
- I2C sensor detection
- Web UI accessibility
- REST API endpoints
- Service status

### Detailed Output

```
[INFO] Testing remote binary on: 192.168.1.100
[INFO] Binary path: /opt/monitoring-control/bin/monitoring-control-system

[INFO] Testing binary existence and permissions...
[PASS] ✓ Binary exists on 192.168.1.100: /opt/monitoring-control/bin/monitoring-control-system

[INFO] Testing binary help output...
[PASS] ✓ Binary help output works

[INFO] Testing binary version...
[PASS] ✓ Binary version command works

[INFO] Checking library dependencies...
[PASS] ✓ All library dependencies are available

[INFO] Testing binary startup (5 second timeout)...
[PASS] ✓ Binary starts and runs (terminated after timeout)

[INFO] Checking system resources...
[PASS] ✓ System memory available: 450M

[INFO] Testing sensor connectivity...
[PASS] ✓ BH1750 sensor found on I2C bus

[INFO] Testing web UI accessibility...
[PASS] ✓ Web UI is running and accessible

[INFO] Testing REST API endpoints...
[PASS] ✓ API endpoints responding

============================================================
Test Summary
============================================================
Passed: 10
Failed: 0
[PASS] ✓ All tests passed!
```

## Test Integration

### Add to Deploy Helpers

```bash
source scripts/deploy-helpers.sh

# After deployment
deploy_to_board true true  # Deploy and start service
sleep 2

# Test on board
python3 scripts/test-binary.py \
  /opt/monitoring-control/bin/monitoring-control-system \
  --remote 192.168.1.100
```

### CI/CD Integration

Add to your CI pipeline:

```bash
#!/bin/bash
# Build
mkdir -p build && cd build
cmake -DCMAKE_BUILD_TYPE=Release -DENABLE_TESTS=ON ..
make -j$(nproc)
cd ..

# Quick test
./scripts/quick-test.sh ./build/bin/monitoring-control-system

# Or comprehensive test
python3 scripts/test-binary.py ./build/bin/monitoring-control-system --verbose
```

## Manual Testing Procedures

### Test 1: Binary Execution

```bash
# Local
./build/bin/monitoring-control-system --help

# Remote
ssh root@192.168.1.100 "/opt/monitoring-control/bin/monitoring-control-system --help"
```

### Test 2: Sensor Reading

```bash
# Check if sensor is on I2C bus
i2cdetect -y 1

# Should show:
#      0  1  2  3  4  5  6  7  8  9  a  b  c  d  e  f
# 00:          -- -- -- -- -- -- -- -- -- -- -- -- --
# 10: -- -- -- -- -- -- -- -- -- -- -- -- -- -- -- --
# 20: -- -- -- 23 -- -- -- -- -- -- -- -- -- -- -- --
# 30: -- -- -- -- -- -- -- -- -- -- -- -- -- -- -- --
```

### Test 3: Web Dashboard

Access via browser:
```
http://<board-ip>:8080
```

Should show:
- Dashboard with real-time sensor data
- Alarm status
- System diagnostics
- Configuration interface

### Test 4: REST API

```bash
# Get sensors
curl http://192.168.1.100:8080/api/sensors

# Get recent readings
curl http://192.168.1.100:8080/api/readings?limit=10

# Get alarms
curl http://192.168.1.100:8080/api/alarms

# Get diagnostics
curl http://192.168.1.100:8080/api/diagnostics
```

### Test 5: Logs

```bash
# View service logs
ssh root@192.168.1.100 "journalctl -u monitoring-system.service"

# Follow logs in real-time
ssh root@192.168.1.100 "journalctl -u monitoring-system.service -f"

# Or use helper
source scripts/deploy-helpers.sh
view_board_logs
```

### Test 6: Performance

```bash
# Monitor CPU and memory usage
watch -n 1 'ssh root@192.168.1.100 "top -n 1 | grep monitoring"'

# Check process status
ssh root@192.168.1.100 "ps aux | grep monitoring-control-system"

# Check open files
ssh root@192.168.1.100 "lsof -p \$(pgrep monitoring-control)"
```

## Troubleshooting Tests

### Binary Not Found

```bash
# Check path
test -f ./build/bin/monitoring-control-system && echo "Found" || echo "Not found"

# List binaries
find . -name "monitoring-control-system" -type f
```

### Dependencies Missing

```bash
# Check all dependencies
ldd ./build/bin/monitoring-control-system

# Install missing libraries
sudo apt-get install libspdlog-dev libyaml-cpp-dev libsqlite3-dev
```

### Sensor Not Detected

```bash
# Check I2C bus is available
ls -la /dev/i2c*

# Scan for devices
i2cdetect -l  # List I2C buses
i2cdetect -y 1  # Scan bus 1

# If no devices found:
# 1. Check sensor wiring
# 2. Verify I2C address (0x23 or 0x5C)
# 3. Check kernel module: modprobe i2c-dev
```

### Web UI Not Accessible

```bash
# Check if service is running
systemctl status monitoring-system.service

# Check port is listening
netstat -tuln | grep 8080
# or
ss -tuln | grep 8080

# Check firewall
sudo ufw status
sudo ufw allow 8080
```

### Segmentation Fault

```bash
# Get core dump info
dmesg | tail -20

# Run with debug symbols
gdb ./build/bin/monitoring-control-system
(gdb) run
# When it crashes:
(gdb) bt  # Backtrace

# Or enable core dumps
ulimit -c unlimited
./build/bin/monitoring-control-system
# Check for core dump file
```

## Automated Test Workflow

```bash
#!/bin/bash
# Full test workflow

set -e

PROJECT_DIR="$(cd "$(dirname "$0")" && pwd)"
cd "$PROJECT_DIR"

# Build
echo "Building..."
mkdir -p build && cd build
cmake -DCMAKE_BUILD_TYPE=Release -DENABLE_TESTS=ON ..
make -j$(nproc)
cd ..

# Quick test
echo "Quick local test..."
./scripts/quick-test.sh ./build/bin/monitoring-control-system

# Comprehensive test
echo "Comprehensive test..."
python3 scripts/test-binary.py ./build/bin/monitoring-control-system --verbose

# If remote testing enabled
if [ -n "$BOARD_IP" ]; then
    echo "Remote tests on $BOARD_IP..."
    ./scripts/quick-test.sh /opt/monitoring-control/bin/monitoring-control-system "$BOARD_IP"
    python3 scripts/test-binary.py \
      /opt/monitoring-control/bin/monitoring-control-system \
      --remote "$BOARD_IP" \
      --verbose
fi

echo "All tests complete!"
```

## See Also

- [Deployment Guide](./deployment.md)
- [Build Guide](./building.md)
- [Quick Start](./quickstart.md)
- [Architecture](./architecture.md)
