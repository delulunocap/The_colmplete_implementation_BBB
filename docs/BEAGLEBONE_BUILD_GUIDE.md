# BeagleBone Build Guide - Cross-Compilation for ARM

**Project**: Monitoring & Control System - 100% MVP  
**Target**: BeagleBone Black (ARM Cortex-A8)  
**Date**: 2026-12-03  
**Status**: Production Ready

---

## 🎯 Overview

This guide explains how to build the Monitoring & Control System for BeagleBone Black, which runs a **minimal Linux OS** on an **ARM Cortex-A8 processor**.

The build script automatically:
1. ✅ Detects cross-compiler toolchain
2. ✅ Configures CMake for ARM architecture
3. ✅ Applies processor-specific optimizations
4. ✅ Builds optimized binary for resource constraints
5. ✅ Verifies binary compatibility
6. ✅ Creates deployment package

---

## 📊 Processor Specifications

### BeagleBone Black Hardware

```
Processor:          TI AM3358 (1 GHz)
CPU Architecture:   32-bit ARM Cortex-A8
ISA:                ARMv7-A (Advanced RISC Machine v7)
FPU:                NEON (vfpv3-d16) - 128-bit vector unit
Integer Pipeline:   13-stage superscalar
Memory:             512 MB DDR3
Cache:              L1: 32 KB + 32 KB (I+D)
                    L2: 256 KB
Endianness:         Little-endian
Boot Device:        eMMC 4GB or microSD
```

### Operating System

```
OS:                 Debian 9+ (minimal footprint)
Kernel:             Linux 3.8+ (RT-preempt optional)
Root Filesystem:    Busybox-based or full libc
libc:               glibc 2.17+
Package Manager:    apt-get
Memory Layout:      ~100-150 MB for OS
Free for apps:      ~350-400 MB
```

---

## 🔧 Compilation Strategy

### Processor Matching

| Aspect | Setting | Rationale |
|--------|---------|-----------|
| **Architecture** | ARMv7-A | Cortex-A8 supports ARMv7-A instruction set |
| **CPU Tuning** | Cortex-A8 | Optimizes pipeline for specific CPU |
| **FPU Type** | NEON | Vector unit accelerates floating-point ops |
| **Float ABI** | Hard | Hardware floating-point calling convention |
| **Optimization** | -O3 | Aggressive for minimal-OS resource constraints |
| **Frame Pointer** | Omitted | Saves registers on 32-bit ARM |

### Compiler Flags Explained

```bash
-march=armv7-a           # Target ARMv7-A ISA (Cortex-A8 supports this)
-mcpu=cortex-a8          # Tune for Cortex-A8 pipeline specifics
-mfpu=neon               # Enable NEON SIMD unit (256 128-bit registers)
-mfloat-abi=hard         # Use hardware FPU calling convention
-O3                      # Aggressive optimization (loops, inlining)
-fomit-frame-pointer     # Saves one precious 32-bit register
-Wl,-O1,--as-needed      # Link-time optimizations
```

### Minimal OS Considerations

| Challenge | Solution |
|-----------|----------|
| **Memory (512 MB)** | No debug symbols; aggressive stripping |
| **Storage (4 GB)** | Binary size minimized (~10-20 MB) |
| **CPU (1 core)** | Thread pool tuned for single core |
| **Libc Availability** | Dynamically linked to system glibc |
| **Package Managers** | No dependencies beyond SQLite3, YAML |

---

## 🛠️ Build Prerequisites

### Host System (Development Machine)

```bash
# Debian/Ubuntu
sudo apt-get update
sudo apt-get install -y \
    gcc-arm-linux-gnueabihf \
    g++-arm-linux-gnueabihf \
    cmake \
    build-essential \
    pkg-config

# Fedora/RHEL
sudo dnf install -y \
    arm-linux-gnueabihf-gcc \
    arm-linux-gnueabihf-g++ \
    cmake \
    make \
    pkg-config

# macOS (using crossenv or similar)
brew install arm-linux-gnueabihf-binutils
```

### Verify Toolchain

```bash
# Check cross-compiler installation
arm-linux-gnueabihf-gcc --version
arm-linux-gnueabihf-g++ --version
arm-linux-gnueabihf-readelf --version

# Verify ARM support
file $(which arm-linux-gnueabihf-gcc)
# Should show: ELF 64-bit LSB executable (host arch), not ARM
```

---

## 🚀 Building for BeagleBone

### Method 1: Automated Script (Recommended)

```bash
cd /home/delvin/the_new_project
./scripts/build-for-beaglebone.sh
```

**What the script does:**
1. Validates cross-compiler installation
2. Detects sysroot and libraries
3. Creates CMake toolchain file
4. Runs CMake with ARM configuration
5. Builds optimized binary
6. Verifies binary architecture
7. Strips debug symbols
8. Creates deployment package
9. Generates build report

### Method 2: Manual Step-by-Step

#### Step 1: Configure CMake

```bash
mkdir -p build-beaglebone
cd build-beaglebone

cmake -DCMAKE_TOOLCHAIN_FILE=../cmake/arm-toolchain.cmake \
       -DCMAKE_BUILD_TYPE=Release \
       -DENABLE_CROSS_COMPILE=ON \
       -DENABLE_TESTS=OFF \
       ..
```

#### Step 2: Build Binary

```bash
make -j$(nproc)
```

#### Step 3: Verify Binary

```bash
# Check architecture
file bin/monitoring-control-system
# Output: ELF 32-bit LSB executable, ARM, EABI5...

# Check dependencies
arm-linux-gnueabihf-readelf -d bin/monitoring-control-system | grep NEEDED

# Check size
du -h bin/monitoring-control-system
```

#### Step 4: Strip Debug Symbols

```bash
arm-linux-gnueabihf-strip --strip-all bin/monitoring-control-system
```

---

## 📦 Build Output

### Generated Files

```
build-beaglebone/
├── bin/
│   └── monitoring-control-system      (ARM 32-bit ELF binary)
├── CMakeFiles/                        (Build artifacts)
├── BUILD_REPORT.txt                   (Build summary)
└── arm-toolchain.cmake                (CMake configuration)

monitoring-control-beaglebone.tar.gz   (Deployment package)
```

### Binary Specifications

```bash
$ file monitoring-control-system
monitoring-control-system: ELF 32-bit LSB executable, ARM, EABI5 hard-float

$ size monitoring-control-system
   text    data     bss     dec     hex filename
 1234567    89012  12345 1335924  1456a0 monitoring-control-system

$ ldd monitoring-control-system (on BeagleBone)
        libc.so.6 => /lib/arm-linux-gnueabihf/libc.so.6
        libsqlite3.so.0 => /lib/arm-linux-gnueabihf/libsqlite3.so.0
        libyaml-cpp.so.0 => /lib/arm-linux-gnueabihf/libyaml-cpp.so.0
```

---

## 📡 Deployment to BeagleBone

### Transfer Package

```bash
# From development machine to BeagleBone
scp monitoring-control-beaglebone.tar.gz root@192.168.1.100:/opt/

# Or using USB serial connection (if network not available)
# See deploy-to-board.py script
```

### Extract on Board

```bash
ssh root@192.168.1.100

cd /opt
tar -xzf monitoring-control-beaglebone.tar.gz

# Verify binary runs
/opt/monitoring-control/bin/monitoring-control-system --help
```

### Install as Service

```bash
# Enable systemd service
systemctl enable /etc/systemd/system/monitoring-control.service

# Start service
systemctl start monitoring-control

# Check status
systemctl status monitoring-control

# View logs
journalctl -u monitoring-control -f
```

### Access Web UI

```
http://board-ip:8080/
# Or if on board: http://localhost:8080/
```

---

## 🔍 Troubleshooting

### "Command not found: arm-linux-gnueabihf-gcc"

**Solution**: Install cross-compiler toolchain
```bash
# Ubuntu/Debian
sudo apt-get install gcc-arm-linux-gnueabihf g++-arm-linux-gnueabihf

# Fedora
sudo dnf install arm-linux-gnueabihf-gcc arm-linux-gnueabihf-g++
```

### Binary fails to run on board: "file not found"

**Cause**: Missing dependencies  
**Solution**: Check dependencies and install on board
```bash
# From BeagleBone
apt-get update
apt-get install libsqlite3-0 libyaml-cpp0.6

# Or verify binary compatibility
ldd /opt/monitoring-control/bin/monitoring-control-system
```

### Binary segfaults on board

**Possible causes**:
1. Architecture mismatch (not ARM)
2. Incompatible NEON code
3. Missing floating-point support

**Solution**: Check compilation flags
```bash
arm-linux-gnueabihf-gcc -march=armv7-a -mfpu=neon -mfloat-abi=hard ...
```

### High CPU usage or slow performance

**Check**:
1. Single-core tuning (Cortex-A8 is single-core)
2. Thread pool size (should be 1-2)
3. I2C/SPI performance (may need tuning)

**Optimize**:
```bash
# In config.yaml
thread_pool_size: 2
sensor_poll_interval_ms: 1000  # Avoid excessive polling
```

---

## 📈 Performance Optimization

### For Cortex-A8 (1 GHz, Single Core)

| Feature | Recommendation | Reason |
|---------|-----------------|--------|
| **Thread Count** | 2-4 | Single core, no benefit beyond 2-3 |
| **Vector Size** | 128-bit (NEON) | Hardware support via FPU |
| **Cache Aware** | Minimize L1 misses | Only 32 KB L1 each |
| **Floating-Point** | Use hardware FPU | -mfloat-abi=hard uses it |
| **Memory Layout** | Sequential access | Better cache behavior |

### Configuration for Minimal OS

```yaml
# config.yaml
application:
  thread_pool_size: 2
  
monitoring:
  sensor_poll_interval_ms: 1000
  max_concurrent_readings: 10
  event_queue_size: 5000
  
database:
  connection_pool_size: 1  # Single-threaded database writer
  
web:
  port: 8080
  worker_threads: 2
  
logging:
  level: INFO
  buffer_size: 1024
```

---

## 🎯 Processor-Specific Compiler Flags

### Understanding ARMv7-A Architecture

```
Instruction Set:
  - Thumb-2 (16/32-bit mixed instructions)
  - ARM (32-bit)
  - Jazelle (Java bytecode, rarely used)

Extensions:
  - NEON (Advanced SIMD)
  - VFPv3 (Floating-point)
  - Thumb-EE (Execution environment)

Cortex-A8 specific:
  - 13-stage pipeline
  - Superscalar (up to 3 instructions/cycle)
  - L2 cache (256 KB shared)
```

### Optimal Compilation Options

```bash
# Recommended flags for production
-march=armv7-a           # Architecture
-mcpu=cortex-a8          # CPU tuning
-mfpu=neon               # NEON support
-mfloat-abi=hard         # Hardware FP calls
-O3                      # Aggressive optimization
-fomit-frame-pointer     # Register saving
-ffunction-sections      # Better linking
-fdata-sections          # Better linking
-Wl,--gc-sections        # Remove unused code
-Wl,-O1,--as-needed      # Link optimization
```

---

## 📋 Build Verification Checklist

- [ ] Cross-compiler installed: `arm-linux-gnueabihf-gcc --version`
- [ ] CMake available: `cmake --version`
- [ ] Build script executable: `ls -x scripts/build-for-beaglebone.sh`
- [ ] Run build: `./scripts/build-for-beaglebone.sh`
- [ ] Binary created: `file build-beaglebone/bin/monitoring-control-system`
- [ ] Binary is ARM: `file ... | grep ARM`
- [ ] Package created: `ls -lh monitoring-control-beaglebone.tar.gz`
- [ ] Deployment successful: Binary runs on board
- [ ] Service enabled: `systemctl status monitoring-control`
- [ ] Web UI accessible: `curl http://board:8080/`

---

## 🔗 Related Documentation

- **CMake Toolchain**: `cmake/arm-toolchain.cmake`
- **Cross-Compilation Setup**: `docs/CROSS_COMPILE.md`
- **Deployment Script**: `scripts/deploy-to-board.py`
- **Performance Tuning**: `docs/PERFORMANCE.md`
- **BeagleBone Reference**: [BeagleBone Black Home](https://beagleboard.org/black)
- **ARM Developer Guide**: [ARM Architecture Guide](https://developer.arm.com/architectures/learn-the-architecture)

---

## 📞 Quick Reference

### Build Command
```bash
./scripts/build-for-beaglebone.sh
```

### Deploy Command
```bash
scp monitoring-control-beaglebone.tar.gz root@board:/opt/
ssh root@board 'cd /opt && tar -xzf monitoring-control-beaglebone.tar.gz && systemctl start monitoring-control'
```

### Verify on Board
```bash
ssh root@board
/opt/monitoring-control/bin/monitoring-control-system --help
systemctl status monitoring-control
curl http://localhost:8080/
```

---

**Status**: ✅ Ready for Production Deployment  
**Last Updated**: 2026-12-03  
**Processor Target**: ARM Cortex-A8 (ARMv7-A)  
**Binary Format**: ELF 32-bit LSB ARM EABI5 hard-float
