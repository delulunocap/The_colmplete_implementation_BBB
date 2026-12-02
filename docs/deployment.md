# Deployment Guide

Deploying the monitoring control system to a BeagleBone board via serial connection.

## Prerequisites

### Hardware
- BeagleBone Black, BeagleBone Green, or compatible board
- BH1750 light sensor connected on I2C bus (address 0x23)
- Serial connection (USB to TTL adapter) connected to board UART
- Micro-USB power for board

### Software
- Linux host with Python 3
- pyserial library: `pip install pyserial`
- Compiled binary for ARM target: `./build/bin/monitoring-control-system`
- Configuration files in `config/` directory
- Web UI assets in `web/` directory

## Build for Target

Before deployment, cross-compile for BeagleBone (ARM):

```bash
# From project root
mkdir -p build-arm
cd build-arm

# Configure for ARM target
cmake -DCMAKE_BUILD_TYPE=Release \
       -DENABLE_CROSS_COMPILE=ON \
       -DCMAKE_TOOLCHAIN_FILE=../cmake/arm-linux-gnueabihf.cmake \
       ..

# Build
make -j$(nproc)

# Binary will be at: build-arm/bin/monitoring-control-system
cd ..
```

## Serial Connection Setup

### Identify Serial Port

```bash
# List available serial ports
ls -la /dev/tty*

# Common locations:
# /dev/ttyUSB0  - USB adapter
# /dev/ttyS0    - Built-in serial
```

### Set Environment Variables (Optional)

```bash
export BOARD_TTY=/dev/ttyUSB0
export BOARD_BAUD=115200
export BINARY_PATH=./build-arm/bin/monitoring-control-system
```

## Deployment

### Basic Deployment (Binary Only)

```bash
python3 scripts/deploy-to-board.py \
  --tty /dev/ttyUSB0 \
  --binary ./build-arm/bin/monitoring-control-system
```

### Full Deployment (Binary + Config + Web + Service)

```bash
python3 scripts/deploy-to-board.py \
  --tty /dev/ttyUSB0 \
  --binary ./build-arm/bin/monitoring-control-system \
  --config-dir config \
  --web-dir web \
  --service \
  --start
```

### Deployment with Environment Variables

```bash
export BOARD_TTY=/dev/ttyUSB0
export BOARD_BAUD=115200
export BINARY_PATH=./build-arm/bin/monitoring-control-system

python3 scripts/deploy-to-board.py --service --start
```

### Verbose Output

```bash
python3 scripts/deploy-to-board.py --verbose --tty /dev/ttyUSB0
```

## Deployment Script Options

```
--tty DEVICE           Serial device (default: /dev/ttyUSB0)
--baud RATE           Serial baud rate (default: 115200)
--binary PATH         Path to compiled binary
--config-dir DIR      Configuration directory (default: config)
--web-dir DIR         Web assets directory (default: web)
--service, -s         Setup systemd service
--start               Start the service after deployment
-v, --verbose         Verbose output
```

## Deployment Process

The script performs these steps:

1. **Connect** - Establishes serial connection to board
2. **Transfer Binary** - Encodes binary in base64 and transfers over serial
   - Creates `/opt/monitoring-control/bin/` directory
   - Transfers file with progress updates
   - Verifies transfer completion
   - Sets executable permissions
   - Tests execution (--help)

3. **Transfer Configuration** - Copies YAML/JSON config files
   - Creates `/opt/monitoring-control/config/` directory
   - Transfers each config file
   - Preserves file structure

4. **Transfer Web Assets** - Copies HTML/CSS/JS/images
   - Creates `/opt/monitoring-control/web/` directory
   - Preserves directory hierarchy
   - Only transfers web-compatible files

5. **Setup Service** (if --service flag)
   - Creates `/etc/systemd/system/monitoring-system.service`
   - Enables systemd service
   - Loads systemd configuration

6. **Start Service** (if --start flag)
   - Starts monitoring-system service
   - Verifies service is running
   - Checks systemd status

7. **Verify** - Confirms all directories exist on board

## Deployment Directory Structure

After deployment, board will have:

```
/opt/monitoring-control/
├── bin/
│   └── monitoring-control-system
├── config/
│   ├── config.yaml
│   └── strings.en.json
└── web/
    ├── index.html
    ├── css/
    ├── js/
    └── assets/
```

## Service Management

After service deployment, manage via systemd:

```bash
# Check status
ssh root@192.168.1.100 "systemctl status monitoring-system.service"

# Start service
ssh root@192.168.1.100 "systemctl start monitoring-system.service"

# Stop service
ssh root@192.168.1.100 "systemctl stop monitoring-system.service"

# View logs
ssh root@192.168.1.100 "journalctl -u monitoring-system.service -f"

# Restart service
ssh root@192.168.1.100 "systemctl restart monitoring-system.service"
```

## Testing Deployed Binary

### Quick Test After Deployment

```bash
# Simple one-command test
./scripts/test-deployed.sh 192.168.1.100

# Or using deployment helpers
source scripts/deploy-helpers.sh
verify_deployment
test_deployed_binary
```

### Comprehensive Test

```bash
# Full diagnostic test
./scripts/test-deployed.sh 192.168.1.100 /opt/monitoring-control/bin/monitoring-control-system full

# Or
source scripts/deploy-helpers.sh
test_deployed_binary_full
```

### Integration with Deployment

```bash
# Deploy, then test
source scripts/deploy-helpers.sh
quick_deploy  # Build, deploy, start
verify_deployment  # Quick check
test_deployed_binary  # Full test
```

## Accessing Application

After deployment and service start:

### Web Dashboard
```
http://<board-ip>:8080
```

### REST API
```
http://<board-ip>:8080/api/sensors
http://<board-ip>:8080/api/readings
http://<board-ip>:8080/api/alarms
```

### Device Terminal
```bash
ssh root@192.168.1.100

# Check if service is running
systemctl status monitoring-system.service

# View real-time logs
journalctl -u monitoring-system.service -f

# Test sensor directly
/opt/monitoring-control/bin/monitoring-control-system --test
```

## Troubleshooting

### Serial Connection Issues

```bash
# Check serial port permissions
ls -la /dev/ttyUSB0

# Add user to dialout group (requires reboot)
sudo usermod -a -G dialout $USER

# Change permissions (temporary)
sudo chmod 666 /dev/ttyUSB0
```

### Transfer Timeout

Increase timeout values in script or use smaller binary:
```bash
# Strip debug symbols
arm-linux-gnueabihf-strip build-arm/bin/monitoring-control-system
```

### Binary Execution Failed

Check board has required libraries:
```bash
ssh root@192.168.1.100 "ldd /opt/monitoring-control/bin/monitoring-control-system"
```

### Service Won't Start

Check service logs:
```bash
ssh root@192.168.1.100 "journalctl -u monitoring-system.service -n 50"
```

Check permissions on binary:
```bash
ssh root@192.168.1.100 "ls -la /opt/monitoring-control/bin/"
```

### I2C Sensor Not Found

Verify BH1750 sensor connection:
```bash
ssh root@192.168.1.100 "i2cdetect -y 1"
```

Should see device at address 0x23 or 0x5C depending on configuration.

## Performance Tips

### Reduce Transfer Time

1. **Strip binary** - Remove debug symbols
   ```bash
   arm-linux-gnueabihf-strip build-arm/bin/monitoring-control-system
   ```

2. **Optimize build** - Use smaller configuration
   ```bash
   cmake -DCMAKE_BUILD_TYPE=Release -DENABLE_TESTS=OFF ..
   ```

3. **Increase baud rate** - If board supports higher rates
   ```bash
   python3 scripts/deploy-to-board.py --baud 230400
   ```

### Optimize Runtime

1. **Adjust logging level** - In config.yaml
2. **Tune sensor sampling rate** - In config.yaml
3. **Enable caching** - Configure in application settings

## Rollback

If deployment fails or needs rollback:

```bash
# Stop service
ssh root@192.168.1.100 "systemctl stop monitoring-system.service"

# Remove deployment directory
ssh root@192.168.1.100 "rm -rf /opt/monitoring-control"

# Disable service
ssh root@192.168.1.100 "systemctl disable monitoring-system.service"
ssh root@192.168.1.100 "rm /etc/systemd/system/monitoring-system.service"
ssh root@192.168.1.100 "systemctl daemon-reload"
```

## Security Considerations

- Deployment script assumes trusted serial connection
- No authentication on serial interface
- Configure firewall rules on board for network access
- Change default root password
- Review service configuration for production deployment
- Enable HTTPS if deploying with network access

## See Also

- [Build Guide](./building.md)
- [Configuration](../config/config.yaml)
- [Architecture](./architecture.md)
- [Quick Start](./quickstart.md)
