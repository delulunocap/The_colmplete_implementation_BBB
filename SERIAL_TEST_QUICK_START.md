# Serial Testing - Quick Start Commands

Copy-paste ready commands to test the deployed binary via serial connection.

## Step 1: Identify Serial Port

```bash
# List available serial ports
ls -la /dev/tty*

# Look for /dev/ttyUSB0 (most common with USB adapter)
# or /dev/ttyS0 (built-in serial)
```

## Step 2: Run Quick Test

### **Simplest** (uses defaults: /dev/ttyUSB0 @ 115200 baud)
```bash
./scripts/quick-test-serial.sh
```

### **With Custom Serial Port**
```bash
./scripts/quick-test-serial.sh /dev/ttyUSB0 115200
```

### **With Specific Port Only**
```bash
./scripts/quick-test-serial.sh /dev/ttyUSB1
```

## Step 3: Run Comprehensive Test

### **Python Script - Verbose Output**
```bash
python3 scripts/test-via-serial.py --verbose
```

### **With Custom Serial Port**
```bash
python3 scripts/test-via-serial.py --tty /dev/ttyUSB0 --verbose
```

### **With Custom Baud Rate**
```bash
python3 scripts/test-via-serial.py --tty /dev/ttyUSB0 --baud 115200 --verbose
```

### **Higher Baud Rate (faster)**
```bash
python3 scripts/test-via-serial.py --tty /dev/ttyUSB0 --baud 230400 --verbose
```

## Step 4: Using Deployment Helpers

### **Source the helpers**
```bash
source scripts/deploy-helpers.sh
```

### **Quick serial test**
```bash
test_via_serial
```

### **Comprehensive serial test**
```bash
test_via_serial_full
```

### **With custom serial port**
```bash
source scripts/deploy-helpers.sh
test_via_serial /dev/ttyUSB0 115200
test_via_serial_full /dev/ttyUSB0 115200
```

## Full Workflow Example

```bash
# 1. Navigate to project
cd /home/delvin/the_new_project

# 2. Build
mkdir -p build && cd build
cmake -DCMAKE_BUILD_TYPE=Release -DENABLE_TESTS=ON ..
make -j$(nproc)
cd ..

# 3. Deploy via serial
python3 scripts/deploy-to-board.py --tty /dev/ttyUSB0 --service --start

# 4. Wait for service to start
sleep 3

# 5. Test deployed binary
./scripts/quick-test-serial.sh /dev/ttyUSB0 115200
```

## Using Environment Variables

```bash
# Set board configuration
export BOARD_TTY=/dev/ttyUSB0
export BOARD_BAUD=115200

# Now can use shorter commands
./scripts/quick-test-serial.sh
python3 scripts/test-via-serial.py --verbose

source scripts/deploy-helpers.sh
test_via_serial
test_via_serial_full
```

## Expected Output - Quick Test

```
============================================================
Serial Binary Test
============================================================
ℹ Serial Port: /dev/ttyUSB0
ℹ Baud Rate: 115200

✓ Serial port available: /dev/ttyUSB0

ℹ Running tests via serial connection...

[PASS] ✓ Binary exists and is executable
[PASS] ✓ Binary help works
[PASS] ✓ Version check works
[PASS] ✓ All dependencies available
[PASS] ✓ Binary starts without crashes
[PASS] ✓ Config files present
[PASS] ✓ Web assets present
[PASS] ✓ Service is running
[PASS] ✓ Binary is running
[PASS] ✓ BH1750 sensor found on I2C bus
[PASS] ✓ System resources checked

============================================================
Test Summary
============================================================
✓ All tests passed!
============================================================
```

## Expected Output - Comprehensive Test

```
============================================================
Serial Binary Test Suite Starting
============================================================
Serial Port: /dev/ttyUSB0
Baud Rate: 115200

[INFO] Connected to board

[INFO] Running core tests...
[INFO] Testing binary existence...
[PASS] ✓ Binary exists and is executable

[INFO] Testing binary help...
[PASS] ✓ Binary help works

[INFO] Testing binary version...
[PASS] ✓ Version check works

[INFO] Running execution tests...
[INFO] Checking library dependencies...
[PASS] ✓ All dependencies available

[INFO] Testing binary startup...
[PASS] ✓ Binary starts without crashes

[INFO] Checking configuration files...
[PASS] ✓ Config files present

[INFO] Checking web assets...
[PASS] ✓ Web assets present

[INFO] Running connectivity tests...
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

[INFO] Connection closed

============================================================
Test Summary
============================================================
Passed: 11
Failed: 0
[PASS] ✓ All tests passed!
============================================================
```

## Troubleshooting

### Serial Port Permission Denied
```bash
# Option 1: Change permissions
sudo chmod 666 /dev/ttyUSB0

# Option 2: Add user to dialout group (requires reboot)
sudo usermod -a -G dialout $USER
```

### Serial Port Not Found
```bash
# Check available ports again
ls -la /dev/tty*

# Try different ports
./scripts/quick-test-serial.sh /dev/ttyUSB1 115200
./scripts/quick-test-serial.sh /dev/ttyS0 115200
```

### Connection Timeout
```bash
# Try different baud rates
python3 scripts/test-via-serial.py --baud 9600 --verbose
python3 scripts/test-via-serial.py --baud 230400 --verbose
```

### Tests Fail - Sensor Not Found
```bash
# Check I2C configuration
source scripts/deploy-helpers.sh
test_via_serial_full  # Will show I2C status

# Verify wiring:
# - SDA pin to I2C SDA
# - SCL pin to I2C SCL  
# - GND to ground
# - VCC to 3.3V or 5V
```

## All Available Test Commands

```bash
# Quick tests (fastest)
./scripts/quick-test-serial.sh
./scripts/quick-test-serial.sh /dev/ttyUSB0 115200

# Comprehensive tests (detailed)
python3 scripts/test-via-serial.py --verbose
python3 scripts/test-via-serial.py --tty /dev/ttyUSB0 --baud 115200 --verbose

# Using helpers
source scripts/deploy-helpers.sh
test_via_serial
test_via_serial_full

# Network/SSH tests (require board to be networked)
./scripts/test-deployed.sh 192.168.1.100
python3 scripts/test-binary.py /opt/monitoring-control/bin/monitoring-control-system --remote 192.168.1.100

# Local binary tests (before deployment)
./scripts/quick-test.sh ./build/bin/monitoring-control-system
python3 scripts/test-binary.py ./build/bin/monitoring-control-system --verbose
```

## One-Liner Complete Workflow

```bash
cd /home/delvin/the_new_project && \
mkdir -p build && cd build && cmake -DCMAKE_BUILD_TYPE=Release -DENABLE_TESTS=ON .. && \
make -j$(nproc) && cd .. && \
python3 scripts/deploy-to-board.py --tty /dev/ttyUSB0 --service --start && \
sleep 3 && \
./scripts/quick-test-serial.sh /dev/ttyUSB0 115200
```

## See Also

- [Serial Testing Guide](docs/testing-serial.md)
- [Testing Guide](docs/testing.md)
- [Deployment Guide](docs/deployment.md)
