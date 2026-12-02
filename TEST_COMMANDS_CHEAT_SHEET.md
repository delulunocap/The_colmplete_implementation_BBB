# Test Commands Cheat Sheet

Quick reference for all testing commands.

## Serial Testing (Recommended - No Network Required)

```bash
# QUICK TEST (2 seconds)
./scripts/quick-test-serial.sh

# QUICK TEST with specific port
./scripts/quick-test-serial.sh /dev/ttyUSB0 115200

# COMPREHENSIVE TEST (verbose)
python3 scripts/test-via-serial.py --verbose

# COMPREHENSIVE with custom port
python3 scripts/test-via-serial.py --tty /dev/ttyUSB0 --verbose

# USING HELPERS
source scripts/deploy-helpers.sh
test_via_serial
test_via_serial_full
```

## Network/SSH Testing (Requires Network)

```bash
# QUICK TEST via network
./scripts/test-deployed.sh 192.168.1.100

# QUICK TEST with helpers
source scripts/deploy-helpers.sh
test_deployed_binary

# COMPREHENSIVE TEST
python3 scripts/test-binary.py /opt/monitoring-control/bin/monitoring-control-system --remote 192.168.1.100 --verbose

# COMPREHENSIVE with helpers
source scripts/deploy-helpers.sh
test_deployed_binary_full
```

## Local Binary Testing (Before Deployment)

```bash
# QUICK TEST local binary
./scripts/quick-test.sh ./build/bin/monitoring-control-system

# COMPREHENSIVE TEST local
python3 scripts/test-binary.py ./build/bin/monitoring-control-system --verbose
```

## Full Deployment + Test Workflow

```bash
# BUILD
mkdir -p build && cd build
cmake -DCMAKE_BUILD_TYPE=Release -DENABLE_TESTS=ON ..
make -j$(nproc)
cd ..

# DEPLOY via serial
python3 scripts/deploy-to-board.py --tty /dev/ttyUSB0 --service --start

# WAIT for service
sleep 3

# TEST via serial
./scripts/quick-test-serial.sh /dev/ttyUSB0 115200
```

## Using Environment Variables

```bash
# SET
export BOARD_TTY=/dev/ttyUSB0
export BOARD_BAUD=115200

# USE (no arguments needed)
./scripts/quick-test-serial.sh
python3 scripts/test-via-serial.py --verbose
source scripts/deploy-helpers.sh
test_via_serial
test_via_serial_full
```

## Find Serial Port

```bash
ls -la /dev/tty*
# Look for: /dev/ttyUSB0 or /dev/ttyS0
```

## Permission Fix

```bash
sudo chmod 666 /dev/ttyUSB0
```

## Success Output

```
✓ Binary exists and is executable
✓ Binary help works
✓ Version check works
✓ All dependencies available
✓ Binary starts without crashes
✓ Config files present
✓ Web assets present
✓ Service is running
✓ Binary is running
✓ BH1750 sensor found
✓ System resources checked

Passed: 11
Failed: 0
✓ All tests passed!
```

## Common Issues

| Issue | Fix |
|-------|-----|
| `Permission denied /dev/ttyUSB0` | `sudo chmod 666 /dev/ttyUSB0` |
| `Serial port not found` | `ls -la /dev/tty*` |
| `Connection timeout` | Try different baud: `--baud 9600` or `--baud 230400` |
| `Sensor not found` | Check I2C wiring, run `test_via_serial_full` |
| `Service not running` | `systemctl start monitoring-system.service` |
