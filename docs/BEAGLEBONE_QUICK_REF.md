# BeagleBone Build - Quick Reference Card

## 🎯 Build Processor Matching

```
BeagleBone Black Processor:
  Chip:         TI AM3358
  Architecture: ARM Cortex-A8 (ARMv7-A, 32-bit)
  Clock:        1 GHz (single core)
  FPU:          NEON (128-bit vector unit)
  Float ABI:    Hard (hardware floating-point)
  Endianness:   Little-endian
  OS:           Minimal Linux (Debian-based)

Build Target:
  Cross-Compiler: arm-linux-gnueabihf-gcc
  Binary Format:  ELF 32-bit LSB ARM EABI5 hard-float
  Optimization:   -O3 (Cortex-A8 tuned)
```

---

## 🚀 Quick Start

### 1. Install Cross-Compiler (Ubuntu/Debian)
```bash
sudo apt-get install gcc-arm-linux-gnueabihf g++-arm-linux-gnueabihf cmake
```

### 2. Build for BeagleBone
```bash
cd /home/delvin/the_new_project
./scripts/build-for-beaglebone.sh
```

### 3. Deploy to Board
```bash
scp monitoring-control-beaglebone.tar.gz root@board:/opt/
ssh root@board 'cd /opt && tar -xzf monitoring-control-beaglebone.tar.gz'
ssh root@board 'systemctl start monitoring-control'
```

---

## 🔧 Compiler Flags Explained

| Flag | Purpose | Reason |
|------|---------|--------|
| `-march=armv7-a` | Target ISA | Cortex-A8 supports ARMv7-A |
| `-mcpu=cortex-a8` | CPU tuning | Optimizes for 13-stage pipeline |
| `-mfpu=neon` | SIMD unit | Enables 128-bit vector ops |
| `-mfloat-abi=hard` | FP calls | Uses hardware FPU directly |
| `-O3` | Optimization | Aggressive optimization for minimal OS |
| `-fomit-frame-pointer` | Register save | Saves precious 32-bit register |
| `-Wl,-O1,--as-needed` | Link opts | Reduces binary size |

---

## 📊 Architecture Comparison

```
                    Desktop x86-64    BeagleBone ARM
CPU Cores:          4+                1 (single)
Clock:              2-4 GHz           1 GHz
Memory:             8-32 GB           512 MB
ISA:                x86-64            ARMv7-A
FPU:                AVX2/AVX-512      NEON
Binary Size:        10-100 MB         10-20 MB
Optimization:       -O2               -O3
Compiler:           gcc               arm-linux-gnueabihf-gcc
```

---

## ✅ Verification Checklist

```bash
# 1. Cross-compiler installed?
arm-linux-gnueabihf-gcc --version

# 2. Binary built correctly?
file build-beaglebone/bin/monitoring-control-system
# Should show: ELF 32-bit LSB executable, ARM, ...

# 3. Binary stripped?
du -h build-beaglebone/bin/monitoring-control-system
# Should be < 20 MB

# 4. Dependencies correct?
arm-linux-gnueabihf-readelf -d build-beaglebone/bin/monitoring-control-system | grep NEEDED

# 5. Package created?
ls -lh monitoring-control-beaglebone.tar.gz

# 6. On board, runs?
ssh root@board /opt/monitoring-control/bin/monitoring-control-system --help
```

---

## 🔍 Troubleshooting Quick Fixes

| Issue | Solution |
|-------|----------|
| "arm-linux-gnueabihf-gcc: command not found" | Install: `sudo apt-get install gcc-arm-linux-gnueabihf` |
| Binary is "x86-64" instead of "ARM" | Rebuild: `./scripts/build-for-beaglebone.sh` |
| "file not found" error on board | Missing deps: `apt-get install libsqlite3-0 libyaml-cpp0.6` |
| Segmentation fault on board | Check NEON support: `grep neon /proc/cpuinfo` |
| High CPU usage | Tune thread pool: `thread_pool_size: 1` in config |

---

## 📁 Key Files

```
scripts/build-for-beaglebone.sh    Main build script
cmake/arm-beaglebone.cmake          CMake toolchain
docs/BEAGLEBONE_BUILD_GUIDE.md      Full documentation
config/config.yaml                  Runtime configuration
```

---

## 🌐 Deployment Endpoints

```
SSH:   ssh root@192.168.1.100
SCP:   scp file root@192.168.1.100:/opt/
Web:   http://192.168.1.100:8080/
API:   http://192.168.1.100:8080/api/v1/
Serial: /dev/ttyUSB0 @ 115200 baud
```

---

## 📈 Performance Targets (Cortex-A8, 1 GHz)

```
Startup Time:           < 30 seconds
100 Sensor Polling:     < 50% CPU
Sensor Reading Latency: < 500 ms
Dashboard Load:         < 2 seconds
Memory @ 100 sensors:   < 500 MB
Idle CPU:               < 5%
```

---

## 🎓 ARM Architecture Basics

```
ARMv7-A:        "Application profile" ARM
  Instruction Set:  32-bit ARM + 16-bit Thumb-2
  Pipeline:         Out-of-order execution
  FPU:              VFPv3 / NEON optional
  
Cortex-A8:      First ARMv7-A microarchitecture
  Pipeline:         13 stages (superpipelined)
  Superscalar:      Up to 3 instructions/cycle
  L1 Cache:         32 KB (I+D)
  L2 Cache:         256 KB
  Branch Predict:   Dynamic prediction
  
NEON:           Specialized SIMD coprocessor
  Registers:        32 x 128-bit (Q0-Q31)
  Operations:       128-bit vector operations
  Use Case:         Sensor aggregation, signal processing
```

---

## 🔗 Resources

- **BeagleBone Official**: https://beagleboard.org/black
- **TI AM3358 Datasheet**: https://www.ti.com/product/AM3358
- **ARM Cortex-A8 TRM**: https://developer.arm.com/documentation/ddi0344k/latest
- **ARM NEON Intrinsics**: https://developer.arm.com/architectures/instruction-sets/intrinsics/

---

## 📞 Commands Cheat Sheet

```bash
# Build
./scripts/build-for-beaglebone.sh

# Deploy
scp monitoring-control-beaglebone.tar.gz root@board:/opt/
ssh root@board 'cd /opt && tar -xzf *.tar.gz && systemctl start monitoring-control'

# Monitor
ssh root@board 'journalctl -u monitoring-control -f'

# Access web UI
firefox http://board-ip:8080/

# Update config (without rebuild)
ssh root@board 'nano /opt/monitoring-control/config/config.yaml'
ssh root@board 'systemctl restart monitoring-control'

# Diagnose
ssh root@board
  /opt/monitoring-control/bin/monitoring-control-system --version
  systemctl status monitoring-control
  curl http://localhost:8080/api/v1/diagnostics/health
  df -h
  free -h
  top
```

---

**Last Updated**: 2026-12-03  
**Target**: BeagleBone Black (ARM Cortex-A8)  
**Status**: Production Ready ✅
