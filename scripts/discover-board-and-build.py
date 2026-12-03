#!/usr/bin/env python3
"""
Discover BeagleBone system specs over serial, then generate matching build script.

This script:
1. Connects to board via serial (/dev/ttyUSB0)
2. Reads system information (processor, OS, RAM, etc)
3. Generates optimal build configuration
4. Suggests build commands

Usage:
    python3 discover-board-and-build.py --tty /dev/ttyUSB0 --baud 115200
"""

import os
import sys
import time
import serial
import argparse
import json
import subprocess
from pathlib import Path

class BoardDiscovery:
    def __init__(self, tty, baud, verbose=False):
        self.tty = tty
        self.baud = baud
        self.verbose = verbose
        self.ser = None
        self.board_info = {}

    def log(self, msg, level="INFO"):
        prefix = f"[{level}]"
        print(f"{prefix} {msg}", flush=True)

    def connect(self):
        """Connect to board via serial"""
        try:
            self.log(f"Connecting to {self.tty} at {self.baud} baud...")
            self.ser = serial.Serial(self.tty, self.baud, timeout=2.0)
            time.sleep(0.5)
            self.log("Connected to board")
            return True
        except Exception as e:
            self.log(f"Failed to connect: {e}", "ERROR")
            return False

    def send_cmd(self, cmd, timeout=5.0):
        """Send command and read response"""
        if not self.ser:
            raise RuntimeError("Not connected")

        self.ser.reset_input_buffer()
        self.ser.write((cmd + "\r").encode())

        buf = b""
        start = time.time()
        while time.time() - start < timeout:
            try:
                chunk = self.ser.read(4096)
                if chunk:
                    buf += chunk
                    if b"# " in buf or b"$ " in buf or b"# \r" in buf:
                        time.sleep(0.1)
                        break
            except:
                pass

        result = buf.decode("utf-8", "replace").replace("\r", "")
        return result.strip()

    def discover_processor(self):
        """Discover CPU information"""
        self.log("Discovering processor...")

        # Get CPU info
        cmd = "cat /proc/cpuinfo"
        result = self.send_cmd(cmd)

        self.board_info['cpu_info'] = {}
        for line in result.split('\n'):
            if 'processor' in line and line.startswith('processor'):
                self.board_info['cpu_info']['cores'] = int(line.split(':')[1].strip()) + 1
            if 'model name' in line:
                self.board_info['cpu_info']['model'] = line.split(':')[1].strip()
            if 'BogoMIPS' in line:
                self.board_info['cpu_info']['bogomips'] = float(line.split(':')[1].strip())
            if 'Features' in line:
                self.board_info['cpu_info']['features'] = line.split(':')[1].strip()
            if 'CPU implementer' in line:
                self.board_info['cpu_info']['implementer'] = line.split(':')[1].strip()
            if 'CPU architecture' in line:
                self.board_info['cpu_info']['arch'] = line.split(':')[1].strip()

        # Get current frequency
        cmd = "cat /sys/devices/system/cpu/cpu0/cpufreq/cpuinfo_cur_freq"
        result = self.send_cmd(cmd)
        try:
            freq_khz = int(result)
            self.board_info['cpu_info']['current_freq_ghz'] = freq_khz / 1000000.0
        except:
            self.board_info['cpu_info']['current_freq_ghz'] = 1.0

        self.log(f"Found: {self.board_info['cpu_info']['model']}")
        self.log(f"Cores: {self.board_info['cpu_info']['cores']}")
        self.log(f"Freq: {self.board_info['cpu_info']['current_freq_ghz']:.2f} GHz")

    def discover_os(self):
        """Discover OS and kernel information"""
        self.log("Discovering OS...")

        # Get OS version
        cmd = "cat /etc/os-release"
        result = self.send_cmd(cmd)
        self.board_info['os_info'] = {}
        for line in result.split('\n'):
            if 'NAME=' in line:
                self.board_info['os_info']['name'] = line.split('=')[1].strip().strip('"')
            if 'VERSION=' in line:
                self.board_info['os_info']['version'] = line.split('=')[1].strip().strip('"')

        # Get kernel version
        cmd = "uname -a"
        result = self.send_cmd(cmd)
        self.board_info['os_info']['kernel'] = result

        # Check if minimal OS
        cmd = "ls /bin/systemd >/dev/null 2>&1 && echo 'systemd' || echo 'minimal'"
        result = self.send_cmd(cmd)
        self.board_info['os_info']['init_system'] = result

        self.log(f"OS: {self.board_info['os_info'].get('name', 'Unknown')}")
        self.log(f"Kernel: {self.board_info['os_info']['kernel'][:50]}...")

    def discover_memory(self):
        """Discover memory information"""
        self.log("Discovering memory...")

        cmd = "free -h"
        result = self.send_cmd(cmd)
        self.board_info['memory'] = result

        # Parse total memory
        lines = result.split('\n')
        for line in lines:
            if 'Mem:' in line:
                parts = line.split()
                self.board_info['total_memory'] = parts[1]
                self.log(f"Total Memory: {self.board_info['total_memory']}")

    def discover_storage(self):
        """Discover storage information"""
        self.log("Discovering storage...")

        cmd = "df -h /"
        result = self.send_cmd(cmd)
        self.board_info['storage'] = result

        lines = result.split('\n')
        if len(lines) > 1:
            parts = lines[1].split()
            self.board_info['root_size'] = parts[1]
            self.log(f"Root FS: {self.board_info['root_size']}")

    def discover_network(self):
        """Discover network information"""
        self.log("Discovering network...")

        cmd = "ip addr show"
        result = self.send_cmd(cmd, timeout=3.0)
        self.board_info['network'] = result[:200]  # Truncate

    def discover_all(self):
        """Run all discovery"""
        self.log("=" * 70)
        self.log("BOARD DISCOVERY OVER SERIAL")
        self.log("=" * 70)

        try:
            self.discover_processor()
            self.discover_os()
            self.discover_memory()
            self.discover_storage()
            self.discover_network()

            self.log("=" * 70)
            self.log("DISCOVERY COMPLETE")
            self.log("=" * 70)
            return True
        except Exception as e:
            self.log(f"Discovery failed: {e}", "ERROR")
            return False

    def print_summary(self):
        """Print discovered information"""
        print("\n" + "=" * 80)
        print("BEAGLEBONE SYSTEM SUMMARY")
        print("=" * 80 + "\n")

        print("PROCESSOR:")
        for key, val in self.board_info.get('cpu_info', {}).items():
            print(f"  {key}: {val}")

        print("\nOPERATING SYSTEM:")
        for key, val in self.board_info.get('os_info', {}).items():
            print(f"  {key}: {val}")

        print(f"\nMEMORY: {self.board_info.get('total_memory', 'Unknown')}")
        print(f"STORAGE: {self.board_info.get('root_size', 'Unknown')}")

        print("\n" + "=" * 80)

    def generate_build_config(self):
        """Generate optimal build configuration"""
        print("\n" + "=" * 80)
        print("RECOMMENDED BUILD CONFIGURATION")
        print("=" * 80 + "\n")

        config = {}

        # Detect architecture
        features = self.board_info.get('cpu_info', {}).get('features', '')

        if 'neon' in features.lower():
            config['fpu'] = 'neon'
            print("✓ NEON support detected")
        else:
            config['fpu'] = 'vfpv3-d16'
            print("✓ Using VFPv3-D16")

        # Detect hard float capability
        if 'vfp' in features.lower() or 'neon' in features.lower():
            config['float_abi'] = 'hard'
            print("✓ Hard-float ABI recommended")
        else:
            config['float_abi'] = 'soft'
            print("⚠ Soft-float ABI (legacy)")

        # CPU tuning
        cpu_model = self.board_info.get('cpu_info', {}).get('model', '').lower()
        if 'cortex-a8' in cpu_model or 'am3358' in cpu_model:
            config['cpu_tune'] = 'cortex-a8'
            print("✓ Cortex-A8 detected - tuning for 13-stage pipeline")

        # Optimization level
        cores = self.board_info.get('cpu_info', {}).get('cores', 1)
        memory = self.board_info.get('total_memory', '512M')

        if cores == 1:
            config['optimization'] = 'O3'
            config['thread_pool'] = 1
            print("✓ Single-core system - using -O3 optimization")
            print("✓ Thread pool size: 1")
        else:
            config['optimization'] = 'O2'
            config['thread_pool'] = min(cores, 4)
            print(f"✓ {cores}-core system - using -O2 optimization")
            print(f"✓ Thread pool size: {config['thread_pool']}")

        # Minimal OS settings
        if '512' in memory or '256' in memory:
            config['minimal_os'] = True
            print("✓ Minimal OS detected - enabling size optimizations")

        config['compiler'] = 'arm-linux-gnueabihf-gcc'
        config['march'] = 'armv7-a'

        print("\n" + "=" * 80)
        print("BUILD COMMAND:")
        print("=" * 80 + "\n")

        self._print_build_command(config)
        self._print_cmake_config(config)

        return config

    def _print_build_command(self, config):
        """Print recommended compiler flags"""
        flags = [
            f"-march={config.get('march', 'armv7-a')}",
            f"-mcpu={config.get('cpu_tune', 'cortex-a8')}",
            f"-mfpu={config.get('fpu', 'neon')}",
            f"-mfloat-abi={config.get('float_abi', 'hard')}",
            f"-{config.get('optimization', 'O3')}",
            "-fomit-frame-pointer",
            "-ffunction-sections",
            "-fdata-sections",
            "-Wl,--gc-sections",
            "-Wl,-O1,--as-needed"
        ]

        print("GCC Compiler Flags:")
        print("  " + " \\\n  ".join(flags))
        print()

    def _print_cmake_config(self, config):
        """Print recommended CMake configuration"""
        print("CMake Configuration:")
        print(f"  -DCMAKE_TOOLCHAIN_FILE=cmake/arm-beaglebone.cmake")
        print(f"  -DCMAKE_BUILD_TYPE=Release")
        print(f"  -DENABLE_CROSS_COMPILE=ON")
        print(f"  -DENABLE_TESTS=OFF")
        print()

    def print_build_script(self):
        """Print the build script to run"""
        print("\n" + "=" * 80)
        print("TO BUILD FOR THIS BOARD:")
        print("=" * 80 + "\n")

        print("1. Install cross-compiler (if not already installed):")
        print("   sudo apt-get install gcc-arm-linux-gnueabihf g++-arm-linux-gnueabihf\n")

        print("2. Run automated build script:")
        print("   cd /home/delvin/the_new_project")
        print("   ./scripts/build-for-beaglebone.sh\n")

        print("3. Deploy to board:")
        print("   scp monitoring-control-beaglebone.tar.gz root@board:/opt/")
        print("   ssh root@board 'cd /opt && tar -xzf monitoring-control-beaglebone.tar.gz'")
        print("   ssh root@board 'systemctl start monitoring-control'\n")

        print("4. Access web UI:")
        board_ip = self.board_info.get('network', 'board-ip')
        if 'inet' in board_ip:
            # Try to extract IP
            parts = board_ip.split('inet')
            if len(parts) > 1:
                ip_part = parts[1].split()[0]
                print(f"   http://{ip_part}:8080/\n")
        else:
            print("   http://board-ip:8080/\n")

    def save_config(self, filename):
        """Save discovered config to JSON"""
        try:
            with open(filename, 'w') as f:
                json.dump(self.board_info, f, indent=2)
            self.log(f"Config saved to {filename}")
        except Exception as e:
            self.log(f"Failed to save config: {e}", "ERROR")

    def cleanup(self):
        """Close serial connection"""
        if self.ser:
            self.ser.close()
            self.log("Serial connection closed")

def main():
    parser = argparse.ArgumentParser(
        description="Discover BeagleBone system specs over serial and generate build config"
    )

    parser.add_argument(
        "--tty",
        default=os.environ.get("BOARD_TTY", "/dev/ttyUSB0"),
        help="Serial device (default: /dev/ttyUSB0)"
    )
    parser.add_argument(
        "--baud",
        type=int,
        default=int(os.environ.get("BOARD_BAUD", "115200")),
        help="Serial baud rate (default: 115200)"
    )
    parser.add_argument(
        "--save",
        help="Save board config to JSON file",
        default="board-config.json"
    )
    parser.add_argument(
        "-v", "--verbose",
        action="store_true",
        help="Verbose output"
    )

    args = parser.parse_args()

    # Create discovery object
    discovery = BoardDiscovery(args.tty, args.baud, args.verbose)

    try:
        # Connect and discover
        if not discovery.connect():
            return 1

        if not discovery.discover_all():
            return 1

        # Print results
        discovery.print_summary()
        discovery.generate_build_config()
        discovery.print_build_script()

        # Save config
        if args.save:
            discovery.save_config(args.save)

        return 0

    except Exception as e:
        discovery.log(f"Error: {e}", "ERROR")
        if args.verbose:
            import traceback
            traceback.print_exc()
        return 1

    finally:
        discovery.cleanup()

if __name__ == "__main__":
    sys.exit(main())
