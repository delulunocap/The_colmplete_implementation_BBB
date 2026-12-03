# Serial Discovery Guide - Auto-Configure Build for Your BeagleBone

**Purpose**: Read your ACTUAL BeagleBone specs over serial and auto-generate optimal build configuration

**Script**: `scripts/discover-board-and-build.py`

---

## 🎯 Quick Start

### Step 1: Connect BeagleBone via Serial
```bash
# Connect USB serial cable to BeagleBone (mini-USB port)
# Should appear as /dev/ttyUSB0 on Linux/Mac
ls -la /dev/ttyUSB*
```

### Step 2: Run Discovery Script
```bash
cd /home/delvin/the_new_project
python3 scripts/discover-board-and-build.py --tty /dev/ttyUSB0 --baud 115200
```

### Step 3: Get Build Configuration
Script will:
1. ✅ Detect your board's processor, OS, memory
2. ✅ Analyze CPU features (NEON, VFP support)
3. ✅ Recommend optimal compiler flags
4. ✅ Suggest build commands
5. ✅ Save config to `board-config.json`

---

## 📊 What Gets Discovered

### Processor Information
```
Cores:           Number of CPU cores
Model:           Exact CPU model (Cortex-A8, Cortex-A9, etc)
Frequency:       Current clock speed
Features:        ISA features (NEON, VFP, etc)
CPU Type:        ARM implementation
Architecture:    ARMv7-A, ARMv8-A, etc
BogoMIPS:        Processor speed estimate
```

### Operating System
```
Name:            OS distribution (Debian, Ubuntu, etc)
Version:         OS version number
Kernel:          Kernel version and compile info
Init System:     systemd or minimal init
```

### System Resources
```
Total Memory:    RAM available
Root Filesystem: Storage size and usage
Network:         IP addresses
Boot Device:     eMMC or microSD
```

### CPU Features (Flags)
```
NEON:            128-bit SIMD unit
VFP:             Floating-point unit
LPAE:            Large Physical Address Extension
SWP:             Software TLB management
```

---

## 🔧 Configuration Generation

Based on discoveries, script recommends:

### Compiler Flags
```bash
-march=armv7-a           # Target architecture
-mcpu=cortex-a8          # CPU-specific tuning
-mfpu=neon               # Floating-point unit
-mfloat-abi=hard         # Hardware FP calling convention
-O3                      # Optimization level
-fomit-frame-pointer     # Register saving
-Wl,-O1,--as-needed      # Linker optimization
```

### Runtime Configuration
```
Thread Pool Size:        Auto-tuned for core count
Memory Buffer:           Based on available RAM
Database Settings:       Optimized for storage
Polling Interval:        Adjusted for CPU load
```

### CMake Settings
```
CMAKE_TOOLCHAIN_FILE:    arm-beaglebone.cmake
CMAKE_BUILD_TYPE:        Release
ENABLE_TESTS:            OFF (embedded)
ENABLE_DISPLAY:          OFF (headless)
```

---

## 📋 Output Example

```
================================================================================
BOARD DISCOVERY OVER SERIAL
================================================================================

[INFO] Connecting to /dev/ttyUSB0 at 115200 baud...
[INFO] Connected to board
[INFO] Discovering processor...
[INFO] Found: ARMv7 Processor rev 2 (v7l)
[INFO] Cores: 1
[INFO] Freq: 1.00 GHz
[INFO] Discovering OS...
[INFO] OS: Debian GNU/Linux 9 (stretch)
[INFO] Discovering memory...
[INFO] Total Memory: 512M

================================================================================
BEAGLEBONE SYSTEM SUMMARY
================================================================================

PROCESSOR:
  cores: 1
  model: ARMv7 Processor rev 2 (v7l)
  current_freq_ghz: 1.0
  features: swp half thumb fastmult vfp edsp neon vfpv3 vfpv3d16 tls vfpv4 idiva idivt vfpd32 lpae evtstrm crc32 dnxp
  implementer: 0x41
  arch: 7

OPERATING SYSTEM:
  name: Debian GNU/Linux
  version: 9 (stretch)
  kernel: Linux beaglebone 4.4.47-ti-r57 #1 SMP Thu Jun 16 20:41:12 UTC 2016 armv7l GNU/Linux
  init_system: systemd

MEMORY: 512M
STORAGE: 3.5G

================================================================================
RECOMMENDED BUILD CONFIGURATION
================================================================================

✓ NEON support detected
✓ Hard-float ABI recommended
✓ Cortex-A8 detected - tuning for 13-stage pipeline
✓ Single-core system - using -O3 optimization
✓ Thread pool size: 1
✓ Minimal OS detected - enabling size optimizations

================================================================================
BUILD COMMAND:
================================================================================

GCC Compiler Flags:
  -march=armv7-a \
  -mcpu=cortex-a8 \
  -mfpu=neon \
  -mfloat-abi=hard \
  -O3 \
  -fomit-frame-pointer \
  -ffunction-sections \
  -fdata-sections \
  -Wl,--gc-sections \
  -Wl,-O1,--as-needed

CMake Configuration:
  -DCMAKE_TOOLCHAIN_FILE=cmake/arm-beaglebone.cmake
  -DCMAKE_BUILD_TYPE=Release
  -DENABLE_CROSS_COMPILE=ON
  -DENABLE_TESTS=OFF

================================================================================
TO BUILD FOR THIS BOARD:
================================================================================

1. Install cross-compiler (if not already installed):
   sudo apt-get install gcc-arm-linux-gnueabihf g++-arm-linux-gnueabihf

2. Run automated build script:
   cd /home/delvin/the_new_project
   ./scripts/build-for-beaglebone.sh

3. Deploy to board:
   scp monitoring-control-beaglebone.tar.gz root@board:/opt/
   ssh root@board 'cd /opt && tar -xzf monitoring-control-beaglebone.tar.gz'
   ssh root@board 'systemctl start monitoring-control'

4. Access web UI:
   http://board-ip:8080/
```

---

## 🔌 Serial Connection Setup

### Hardware
```
BeagleBone has USB mini-B port for serial console
Connected directly to AM3358 UART0
```

### On Linux
```bash
# Check if serial device appears
ls -la /dev/ttyUSB*

# If no device, check dmesg
dmesg | tail -20

# If ftdi driver is needed
sudo modprobe ftdi_sio
```

### On macOS
```bash
# Serial devices appear as /dev/tty.usbserial-*
ls -la /dev/tty.usb*

# May need to install CH340 or FT232 drivers
```

### On Windows
```bash
# Use Device Manager to find COM port
# Or use: mode

# Install PySerial for Python
pip install pyserial
```

---

## 🎯 Processor Detection Examples

### BeagleBone Black (Most Common)
```
Processor:        TI AM3358
CPU:              ARM Cortex-A8
Cores:            1
Freq:             1 GHz
Memory:           512 MB
Features:         NEON, VFPv3-D16
Optimal Flags:    -march=armv7-a -mcpu=cortex-a8 -mfpu=neon -mfloat-abi=hard -O3
```

### BeagleBone Green
```
Processor:        TI AM3358
CPU:              ARM Cortex-A8
Cores:            1
Freq:             1 GHz
Memory:           512 MB
Features:         NEON, VFPv3-D16
Same as BBB
```

### BeagleBone Blue
```
Processor:        TI AM3358
CPU:              ARM Cortex-A8
Cores:            1
Freq:             1 GHz
Memory:           512 MB
Features:         NEON, VFPv3-D16
Same as BBB, additional sensors/PWM
```

### BeagleBone X15
```
Processor:        TI AM5728
CPU:              ARM Cortex-A15 (dual-core)
Cores:            2
Freq:             1.5 GHz
Memory:           2 GB
Features:         NEON, VFPv4
Optimal Flags:    -march=armv7-a -mcpu=cortex-a15 -mfpu=neon -mfloat-abi=hard -O2
Thread Pool:      2-4
```

---

## 🔄 Workflow

```
1. CONNECT
   USB cable: PC -> BeagleBone mini-USB port
   
2. DISCOVER
   python3 discover-board-and-build.py --tty /dev/ttyUSB0
   
3. ANALYZE
   Script detects: CPU, OS, memory, features
   
4. CONFIGURE
   Script generates optimal compiler flags
   
5. BUILD
   ./scripts/build-for-beaglebone.sh
   (uses optimized CMake toolchain)
   
6. DEPLOY
   Transfer .tar.gz to board via SCP/serial
   Extract and start service
   
7. VERIFY
   Access web UI: http://board-ip:8080/
   Check logs, CPU usage, memory usage
```

---

## 🛠️ Advanced Options

```bash
# Save config to specific file
python3 discover-board-and-build.py --save my-board-config.json

# Verbose output
python3 discover-board-and-build.py --verbose

# Custom serial port and baud
python3 discover-board-and-build.py --tty /dev/ttyUSB1 --baud 9600

# Using environment variables
export BOARD_TTY=/dev/ttyUSB0
export BOARD_BAUD=115200
python3 discover-board-and-build.py
```

---

## 📁 Output Files

```
board-config.json
├─ cpu_info:
│  ├─ cores: 1
│  ├─ model: "ARMv7 Processor"
│  ├─ features: "neon vfpv3 ..."
│  └─ current_freq_ghz: 1.0
│
├─ os_info:
│  ├─ name: "Debian GNU/Linux"
│  ├─ version: "9"
│  ├─ kernel: "4.4.47-ti-r57"
│  └─ init_system: "systemd"
│
├─ total_memory: "512M"
└─ root_size: "3.5G"
```

---

## ✅ Troubleshooting

### "Cannot open /dev/ttyUSB0: Permission denied"
```bash
# Add user to dialout group
sudo usermod -a -G dialout $USER
# Log out and back in, or:
sudo su - $USER
```

### "No such device"
```bash
# Check USB connection
lsusb | grep -i serial

# Check if driver loaded
lsmod | grep ftdi_sio

# Try higher baud rate
python3 discover-board-and-build.py --baud 9600
```

### "Timeout: no response from board"
```bash
# Check serial connection
# Try pressing Enter at prompt
# Board might be in U-Boot, not Linux
# May need to interrupt boot sequence
```

### "Command not found on board"
```bash
# Some minimal installs lack certain tools
# Script handles this gracefully
# Falls back to defaults
```

---

## 🎓 What You Learn

This script teaches:
1. **Serial Communication**: Python serial library
2. **System Discovery**: /proc filesystem
3. **ARM Architecture**: Feature detection
4. **Build Optimization**: Processor-specific tuning
5. **Embedded Systems**: Resource constraints

---

## 📞 Reference

```bash
# Full command with all options
python3 discover-board-and-build.py \
  --tty /dev/ttyUSB0 \
  --baud 115200 \
  --save board-config.json \
  --verbose

# Then build
./scripts/build-for-beaglebone.sh

# Then deploy
scp monitoring-control-beaglebone.tar.gz root@board:/opt/
```

---

**Status**: ✅ Ready to discover your board specs and auto-generate build config  
**Script**: `scripts/discover-board-and-build.py`  
**Output**: Optimal compiler flags, CMake config, build commands
