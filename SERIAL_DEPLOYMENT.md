# Serial Deployment Guide

Deploy monitoring-control system to BeagleBone via serial connection (`/dev/ttyUSB0`).

## Overview

**Serial deployment** transfers the application binary via base64 encoding over `/dev/ttyUSB0` at 115200 baud. No network required—suitable for initial board setup or disconnected environments.

**Speed**: ~5-10 minutes depending on binary size (base64 adds ~33% overhead)

## Prerequisites

```bash
pip install pyserial
```

Verify serial connection:
```bash
ls -la /dev/ttyUSB0
```

## Quick Deploy

### Option 1: Deploy Full Package (Recommended)

```bash
# 1. Build package
./scripts/build-for-beaglebone.sh

# 2. Deploy via serial
python3 scripts/deploy-serial.py --package monitoring-control-beaglebone.tar.gz --test
```

### Option 2: Deploy Just Binary

```bash
# Deploy the ARM binary only
python3 scripts/deploy-serial.py --binary ./build-arm/bin/monitoring-control-system --test
```

## Command Reference

### Basic Deployment
```bash
python3 scripts/deploy-serial.py
```
Deploys default package to `/dev/ttyUSB0` at 115200 baud.

### Custom Serial Device
```bash
python3 scripts/deploy-serial.py --tty /dev/ttyUSB1 --baud 115200
```

### With Verbose Output
```bash
python3 scripts/deploy-serial.py --package monitoring-control-beaglebone.tar.gz -v
```

### Run API Test After Deploy
```bash
python3 scripts/deploy-serial.py --package monitoring-control-beaglebone.tar.gz --test
```

### Environment Variables
```bash
export BOARD_TTY=/dev/ttyUSB0
export BOARD_BAUD=115200
python3 scripts/deploy-serial.py
```

## Full Usage

```bash
python3 scripts/deploy-serial.py --help
```

```
usage: deploy-serial.py [-h] [--tty TTY] [--baud BAUD] [--binary BINARY] 
                         [--package PACKAGE] [--test] [-v]

Deploy monitoring-control system to BeagleBone via serial

options:
  -h, --help            show this help message and exit
  --tty TTY             Serial device (default: /dev/ttyUSB0 or BOARD_TTY env)
  --baud BAUD           Serial baud rate (default: 115200 or BOARD_BAUD env)
  --binary BINARY       Path to compiled binary
  --package PACKAGE     Path to deployment package (tar.gz)
  --test, -t            Run API test after deployment
  -v, --verbose         Verbose output

Examples:
  python3 deploy-serial.py --package monitoring-control-beaglebone.tar.gz
  python3 deploy-serial.py --binary ./build-arm/bin/monitoring-control-system
  python3 deploy-serial.py --package monitoring-control-beaglebone.tar.gz --test
  python3 deploy-serial.py --tty /dev/ttyUSB0 --baud 115200 --package monitoring-control-beaglebone.tar.gz -v
```

## What Serial Deployment Does

### 1. Connect to Board
- Establishes serial connection over `/dev/ttyUSB0`
- Waits for shell prompt
- Sends `echo READY` to verify connectivity

### 2. Transfer Binary/Package
- Reads binary or tar.gz from local disk
- Encodes with base64 (adds ~33% size overhead)
- Sends via serial in 512-byte chunks
- Waits for `# ` or `$ ` shell prompt between chunks

**Transfer Speed**: ~100-150 KB/min on 115200 baud

### 3. Extract & Prepare
- Creates `/opt/monitoring-control/` directory structure
- Extracts package or places binary
- Sets executable permissions
- Verifies file exists and is correct

### 4. Install Systemd Service
- Creates `/etc/systemd/system/monitoring-control.service`
- Enables auto-start on boot
- Starts the service immediately
- Verifies service is running

### 5. Test (Optional)
- Runs `curl http://localhost:8080/api/health`
- Checks for API responsiveness
- Shows sample API response

## Deployment Stages Output

```
[INFO] Connecting to /dev/ttyUSB0 at 115200 baud...
[INFO] Connected
[INFO] Board is ready
[INFO] Transferring monitoring-control-beaglebone.tar.gz (5234567 bytes, ...)
[INFO] Creating directory: /opt/monitoring-control
[INFO] Sending binary via serial (base64 encoded)...
[INFO] Transfer progress: 25%
[INFO] Transfer progress: 50%
[INFO] Transfer progress: 75%
[INFO] Transfer progress: 100%
[INFO] Setting executable permission: /opt/monitoring-control/bin/monitoring-control-system
[INFO] Setting up systemd service...
[INFO] Creating systemd service file: /etc/systemd/system/monitoring-control.service
[SUCCESS] Service is running!
[SUCCESS] Deployment completed successfully!
```

## Troubleshooting

### "Failed to connect: [Errno 2] No such file or directory: '/dev/ttyUSB0'"
- **Issue**: Serial device not found
- **Solution**:
  ```bash
  ls /dev/ttyUSB*
  dmesg | grep USB
  ```
- Check USB cable is connected to BeagleBone

### "Transfer progress: 100%" but service won't start
- **Issue**: Binary was corrupted during transfer
- **Solution**:
  ```bash
  ssh root@board
  file /opt/monitoring-control/bin/monitoring-control-system
  /opt/monitoring-control/bin/monitoring-control-system --version
  ```
- Retry deployment or check board logs:
  ```bash
  journalctl -u monitoring-control -n 20
  ```

### Serial connection drops mid-transfer
- **Issue**: Timing issues on slower boards
- **Solution**: Retry with verbose mode to debug:
  ```bash
  python3 scripts/deploy-serial.py -v
  ```
- Increase chunk delay by editing `time.sleep(0.01)` in script

### "Warning: Binary transfer may have been incomplete"
- **Issue**: Didn't see expected completion marker
- **Solution**: Check board manually:
  ```bash
  ssh root@board
  ls -la /opt/monitoring-control/bin/
  ```
- If binary exists and is not corrupted, ignore warning
- If corrupted, retry deployment

### Service running but API not responding
- **Issue**: Application may still be initializing
- **Solution**: Wait 10 seconds and test manually:
  ```bash
  ssh root@board curl http://localhost:8080/api/health
  ```
- Check systemd logs:
  ```bash
  ssh root@board journalctl -u monitoring-control -f
  ```

## Performance Expectations

| Phase | Time | Notes |
|-------|------|-------|
| Connect | 1 sec | Serial handshake |
| Transfer | 5-10 min | Base64 encoding overhead ~33% |
| Extract | 1-2 sec | Untar on board |
| Systemd setup | 2-3 sec | Service installation |
| Start & verify | 3-5 sec | Application initialization |
| **Total** | **~6-15 min** | Depends on binary size |

## After Deployment

### Verify Service is Running
```bash
ssh root@board systemctl status monitoring-control
```

### View Real-time Logs
```bash
ssh root@board journalctl -u monitoring-control -f
```

### Access Web Dashboard
```
http://<board-ip>:8080/
```

### Restart Service
```bash
ssh root@board systemctl restart monitoring-control
```

### Stop Service
```bash
ssh root@board systemctl stop monitoring-control
```

## Redeployment

To deploy an updated build:

```bash
# 1. Rebuild
./scripts/build-for-beaglebone.sh

# 2. Redeploy via serial
python3 scripts/deploy-serial.py --package monitoring-control-beaglebone.tar.gz

# 3. Verify
ssh root@board systemctl status monitoring-control
```

The script will:
- Stop the existing service
- Extract the new package
- Restart the service automatically

## Network-less Operation

Serial deployment requires **no network connectivity** to the board:
- ✅ Works on isolated boards
- ✅ Works on disconnected networks
- ✅ Works in production without internet
- ✅ Works during initial board setup

Perfect for field deployment or secure environments.

## Switching to Network Deployment

Once board is on the network, use faster SSH-based deployment:

```bash
./scripts/deploy-to-beaglebone.sh 192.168.1.100
```

## Serial vs Network Comparison

| Feature | Serial | Network |
|---------|--------|---------|
| Speed | 5-15 min | 1-2 min |
| Requires network | ❌ No | ✅ Yes |
| Requires SSH | ❌ No | ✅ Yes |
| Setup complexity | Low | Medium |
| File transfer | Base64 over serial | SCP |
| Use case | Initial setup, isolated | Ongoing updates |

---

**Status**: ✅ Ready for Production  
**Last Updated**: 2026-12-03  
**Target Board**: BeagleBone Black (ARM Cortex-A8)
