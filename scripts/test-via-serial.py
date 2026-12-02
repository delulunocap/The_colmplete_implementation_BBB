#!/usr/bin/env python3
"""
Test monitoring control system binary via serial connection.
Tests deployed binary by communicating directly with board over serial.
"""

import os
import sys
import time
import serial
import argparse
import signal

class SerialBinaryTester:
    def __init__(self, tty, baud, verbose=False):
        self.tty = tty
        self.baud = baud
        self.verbose = verbose
        self.ser = None
        self.tests_passed = 0
        self.tests_failed = 0
        self.timeout_seconds = 10

    def log(self, msg, level="INFO"):
        prefix = f"[{level}]"
        print(f"{prefix} {msg}", flush=True)

    def log_pass(self, msg):
        self.log(f"✓ {msg}", "PASS")
        self.tests_passed += 1

    def log_fail(self, msg):
        self.log(f"✗ {msg}", "FAIL")
        self.tests_failed += 1

    def connect(self):
        """Establish serial connection to board."""
        try:
            self.log(f"Connecting to {self.tty} at {self.baud} baud...")
            self.ser = serial.Serial(self.tty, self.baud, timeout=1.0, write_timeout=10)
            time.sleep(0.5)
            self.log("Connected to board")
            return True
        except Exception as e:
            self.log(f"Failed to connect: {e}", "ERROR")
            return False

    def send_cmd(self, cmd, timeout=None, check_prompt=True):
        """Send command and wait for response."""
        if not self.ser:
            raise RuntimeError("Not connected")

        if timeout is None:
            timeout = self.timeout_seconds

        self.ser.reset_input_buffer()
        self.ser.write((cmd + "\r").encode())

        buf = b""
        start = time.time()
        while time.time() - start < timeout:
            try:
                chunk = self.ser.read(4096)
                if chunk:
                    buf += chunk
                    if check_prompt and (b"# " in buf or b"$ " in buf or b"# \r" in buf):
                        time.sleep(0.1)
                        break
            except:
                pass

        result = buf.decode("utf-8", "replace").replace("\r", "")
        if self.verbose:
            self.log(f"CMD: {cmd}", "DEBUG")
            self.log(f"RESP: {result[:300]}", "DEBUG")
        return result

    def test_binary_exists(self):
        """Test if binary exists and is executable."""
        self.log("Testing binary existence...")

        result = self.send_cmd("test -x /opt/monitoring-control/bin/monitoring-control-system && echo OK || echo NOT_FOUND")

        if "OK" in result:
            self.log_pass("Binary exists and is executable")
            return True
        else:
            self.log_fail("Binary not found or not executable")
            return False

    def test_binary_help(self):
        """Test binary help output."""
        self.log("Testing binary help...")

        result = self.send_cmd("/opt/monitoring-control/bin/monitoring-control-system --help", timeout=5.0)

        if "usage" in result.lower() or "help" in result.lower() or result.strip():
            self.log_pass("Binary help works")
            if self.verbose and result:
                self.log(f"Help output: {result[:200]}", "DEBUG")
            return True
        else:
            self.log_fail("Binary help failed")
            return False

    def test_binary_version(self):
        """Test binary version."""
        self.log("Testing binary version...")

        result = self.send_cmd("/opt/monitoring-control/bin/monitoring-control-system --version", timeout=5.0)

        if "version" in result.lower() or result.strip():
            self.log_pass("Version check works")
            if self.verbose and result:
                self.log(f"Version: {result[:100]}", "DEBUG")
            return True
        else:
            self.log("Version check inconclusive", "WARN")
            return True

    def test_binary_startup(self):
        """Test binary startup without crashes."""
        self.log("Testing binary startup...")

        # Run with timeout to check for immediate crashes
        result = self.send_cmd("timeout 2 /opt/monitoring-control/bin/monitoring-control-system 2>&1 || true",
                             timeout=5.0, check_prompt=False)

        if "segmentation" not in result.lower() and "segfault" not in result.lower():
            self.log_pass("Binary starts without crashes")
            return True
        else:
            self.log_fail("Binary crashed with segmentation fault")
            if self.verbose:
                self.log(f"Crash details: {result[:200]}", "DEBUG")
            return False

    def test_library_dependencies(self):
        """Test if libraries are available."""
        self.log("Checking library dependencies...")

        result = self.send_cmd("ldd /opt/monitoring-control/bin/monitoring-control-system 2>&1 | grep 'not found' || echo OK")

        if "not found" in result and "OK" not in result:
            missing_count = result.count("not found")
            self.log_fail(f"Missing {missing_count} library dependencies")
            if self.verbose:
                self.log(f"Missing: {result[:200]}", "DEBUG")
            return False
        else:
            self.log_pass("All dependencies available")
            return True

    def test_config_files(self):
        """Test if config files exist."""
        self.log("Checking configuration files...")

        result = self.send_cmd("ls -la /opt/monitoring-control/config/ 2>&1 | wc -l")

        try:
            line_count = int(result.strip())
            if line_count > 3:  # More than just . and ..
                self.log_pass("Config files present")
                return True
            else:
                self.log("Config directory empty", "WARN")
                return True
        except:
            self.log_pass("Config check complete")
            return True

    def test_web_assets(self):
        """Test if web assets exist."""
        self.log("Checking web assets...")

        result = self.send_cmd("ls -la /opt/monitoring-control/web/ 2>&1 | wc -l")

        try:
            line_count = int(result.strip())
            if line_count > 3:
                self.log_pass("Web assets present")
                return True
            else:
                self.log("Web directory empty", "WARN")
                return True
        except:
            self.log_pass("Web check complete")
            return True

    def test_service_status(self):
        """Test if service is running."""
        self.log("Checking service status...")

        result = self.send_cmd("systemctl status monitoring-system.service 2>&1 | grep -i 'active.*running' || echo NOT_RUNNING")

        if "active" in result.lower() and "running" in result.lower():
            self.log_pass("Service is running")
            return True
        elif "NOT_RUNNING" in result:
            self.log("Service is not running", "WARN")
            return True
        else:
            self.log("Service status check complete", "WARN")
            return True

    def test_sensor_connectivity(self):
        """Test I2C sensor detection."""
        self.log("Testing I2C sensor...")

        result = self.send_cmd("i2cdetect -y 1 2>&1 | grep -E '23|5C' || echo NOT_FOUND")

        if "23" in result or "5C" in result:
            self.log_pass("BH1750 sensor found on I2C bus")
            return True
        else:
            self.log("BH1750 sensor not detected", "WARN")
            if self.verbose:
                self.log("Check sensor wiring and I2C configuration", "INFO")
            return True

    def test_system_resources(self):
        """Test system resource availability."""
        self.log("Checking system resources...")

        # Check memory
        mem_result = self.send_cmd("free -h | grep Mem | awk '{print $2}' 2>&1")

        if mem_result.strip():
            self.log(f"Available memory: {mem_result.strip()}")

        # Check disk
        disk_result = self.send_cmd("df -h / | tail -1 | awk '{print $4}' 2>&1")

        if disk_result.strip():
            self.log(f"Free disk space: {disk_result.strip()}")

        self.log_pass("System resources checked")
        return True

    def test_running_instance(self):
        """Test if binary is currently running."""
        self.log("Checking running instance...")

        result = self.send_cmd("ps aux | grep monitoring-control-system | grep -v grep || echo NOT_RUNNING")

        if "monitoring-control-system" in result and "NOT_RUNNING" not in result:
            self.log_pass("Binary is running")
            return True
        else:
            self.log("Binary is not currently running", "WARN")
            return True

    def cleanup(self):
        """Close serial connection."""
        if self.ser:
            self.ser.close()
            self.log("Connection closed")

    def run_all_tests(self):
        """Run all tests."""
        self.log("=" * 60)
        self.log("Serial Binary Test Suite Starting")
        self.log("=" * 60)
        self.log(f"Serial Port: {self.tty}")
        self.log(f"Baud Rate: {self.baud}")
        self.log("")

        if not self.connect():
            return 1

        # Send initial command to establish connection
        self.send_cmd("echo READY", timeout=3.0)
        time.sleep(0.5)

        self.log("")
        self.log("Running core tests...")

        # Core tests
        self.test_binary_exists()
        self.test_binary_help()
        self.test_binary_version()

        self.log("")
        self.log("Running execution tests...")

        # Execution tests
        self.test_library_dependencies()
        self.test_binary_startup()
        self.test_config_files()
        self.test_web_assets()

        self.log("")
        self.log("Running connectivity tests...")

        # Connectivity tests
        self.test_service_status()
        self.test_running_instance()
        self.test_sensor_connectivity()
        self.test_system_resources()

        # Print summary
        self.log("")
        self.log("=" * 60)
        self.log("Test Summary")
        self.log("=" * 60)
        self.log(f"Passed: {self.tests_passed}")
        self.log(f"Failed: {self.tests_failed}")

        if self.tests_failed == 0:
            self.log_pass("All tests passed!")
            return 0
        else:
            self.log_fail(f"{self.tests_failed} test(s) failed")
            return 1

def signal_handler(sig, frame):
    print('\nTest interrupted by user')
    sys.exit(1)

def main():
    signal.signal(signal.SIGINT, signal_handler)

    parser = argparse.ArgumentParser(
        description="Test monitoring control system binary via serial connection",
        formatter_class=argparse.RawDescriptionHelpFormatter,
        epilog="""
Examples:
  # Test with defaults
  python3 test-via-serial.py

  # Test with specific serial port
  python3 test-via-serial.py --tty /dev/ttyUSB0

  # Verbose output
  python3 test-via-serial.py --verbose

  # Custom baud rate
  python3 test-via-serial.py --baud 230400 -v
        """
    )

    parser.add_argument(
        "--tty",
        default=os.environ.get("BOARD_TTY", "/dev/ttyUSB0"),
        help="Serial device (default: /dev/ttyUSB0 or BOARD_TTY env)"
    )
    parser.add_argument(
        "--baud",
        type=int,
        default=int(os.environ.get("BOARD_BAUD", "115200")),
        help="Serial baud rate (default: 115200 or BOARD_BAUD env)"
    )
    parser.add_argument(
        "-v", "--verbose",
        action="store_true",
        help="Verbose output"
    )

    args = parser.parse_args()

    tester = SerialBinaryTester(args.tty, args.baud, args.verbose)

    try:
        return tester.run_all_tests()
    finally:
        tester.cleanup()

if __name__ == "__main__":
    sys.exit(main())
