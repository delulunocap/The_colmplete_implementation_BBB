#!/usr/bin/env python3
"""
Check binary dependencies - see what libraries it needs
"""

import os
import sys
import serial
import time
import argparse

class BinaryChecker:
    def __init__(self, tty, baud):
        self.tty = tty
        self.baud = baud
        self.ser = None

    def log(self, msg, level="INFO"):
        if level == "INFO":
            print(f"[i] {msg}")
        elif level == "PASS":
            print(f"[✓] {msg}")
        elif level == "WARN":
            print(f"[!] {msg}")
        elif level == "ERROR":
            print(f"[✗] {msg}")

    def connect(self):
        try:
            self.ser = serial.Serial(self.tty, self.baud, timeout=0.5, write_timeout=10)
            time.sleep(0.5)
            self.log("Connected to board", "PASS")
            return True
        except Exception as e:
            self.log(f"Failed to connect: {e}", "ERROR")
            return False

    def send_cmd(self, cmd, timeout=5.0):
        """Send command and get response."""
        self.ser.reset_input_buffer()
        self.ser.write((cmd + "\r").encode())

        buf = b""
        start = time.time()
        while time.time() - start < timeout:
            chunk = self.ser.read(4096)
            if chunk:
                buf += chunk
                if b"# " in buf or b"$ " in buf:
                    time.sleep(0.1)
                    break

        result = buf.decode("utf-8", "replace").replace("\r", "")
        return result

    def check(self):
        """Check binary dependencies."""
        try:
            if not self.connect():
                return False

            print("\n" + "="*70)
            print("Binary Dependency Checker")
            print("="*70 + "\n")

            binary = "/opt/monitoring-control/bin/monitoring-control-system"

            # Check with file command (if available)
            self.log("1. Checking binary type...")
            result = self.send_cmd(f"file {binary}")
            if "command not found" not in result.lower():
                print(result)
            else:
                self.log("file command not available", "WARN")

            # Check with readelf (if available)
            self.log("\n2. Checking with readelf (if available)...")
            result = self.send_cmd(f"readelf -h {binary} 2>/dev/null | head -20")
            if result.strip() and "not found" not in result.lower():
                print(result)
            else:
                self.log("readelf not available", "WARN")

            # Check with ldd to see dependencies
            self.log("\n3. Checking binary dependencies with ldd...")
            result = self.send_cmd(f"ldd {binary} 2>&1")
            print(result)

            # Try with LD_DEBUG
            self.log("\n4. Trying to run with LD_DEBUG for detailed error...")
            self.ser.reset_input_buffer()
            self.ser.write(b"LD_DEBUG=libs /opt/monitoring-control/bin/monitoring-control-system 2>&1 | head -50\r")

            buf = b""
            start = time.time()
            while time.time() - start < 5:
                chunk = self.ser.read(4096)
                if chunk:
                    buf += chunk
                time.sleep(0.1)

            result = buf.decode("utf-8", "replace").replace("\r", "")
            if result.strip():
                print(result[:1000])
            else:
                self.log("No output", "WARN")

            # Check what ARM libraries are available
            self.log("\n5. Checking available ARM libraries...")
            result = self.send_cmd("ls -la /lib/ 2>/dev/null | grep -E '(libc|libm|libpthread)'")
            print(result)

            # Check if libc exists
            self.log("\n6. Checking for libc...")
            result = self.send_cmd("ldconfig -p 2>/dev/null | grep libc")
            if result.strip():
                print(result)
            else:
                self.log("ldconfig output:", "INFO")
                result = self.send_cmd("ldconfig -p 2>/dev/null | head -20")
                print(result)

            # Try alternative: Check with strings to see if it's really a binary
            self.log("\n7. Verifying binary integrity with strings...")
            result = self.send_cmd(f"strings {binary} | head -5")
            if result.strip():
                self.log("Binary strings:", "INFO")
                print(result)

            # Check nohup.out for any previous errors
            self.log("\n8. Checking nohup.out for previous errors...")
            result = self.send_cmd("cat /opt/monitoring-control/bin/nohup.out 2>/dev/null")
            if result.strip():
                print(result)
            else:
                self.log("nohup.out not found or empty", "INFO")

            # Check system architecture
            self.log("\n9. Checking system architecture...")
            result = self.send_cmd("uname -m")
            print(result)

            # Check if binary was statically linked
            self.log("\n10. Checking if binary is statically or dynamically linked...")
            result = self.send_cmd(f"ldd {binary} 2>&1 | grep -E '(static|dynamic|not a dynamic)'")
            if result.strip():
                print(result)

            return True

        except Exception as e:
            self.log(f"Error: {e}", "ERROR")
            return False
        finally:
            if self.ser:
                self.ser.close()

def main():
    parser = argparse.ArgumentParser(
        description="Check binary dependencies"
    )
    parser.add_argument(
        "--tty",
        default=os.environ.get("BOARD_TTY", "/dev/ttyUSB0"),
        help="Serial device"
    )
    parser.add_argument(
        "--baud",
        type=int,
        default=int(os.environ.get("BOARD_BAUD", "115200")),
        help="Serial baud rate"
    )

    args = parser.parse_args()

    checker = BinaryChecker(args.tty, args.baud)
    success = checker.check()

    sys.exit(0 if success else 1)

if __name__ == "__main__":
    main()
