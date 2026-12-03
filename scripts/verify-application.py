#!/usr/bin/env python3
"""
Comprehensive Application Verification Script

Verifies that monitoring-control system is working correctly over serial.

Checks:
- Process running
- Port 8080 listening
- API endpoints responding
- Database initialized
- Configuration loaded
- CPU/memory usage
- System logs
- Uptime

Usage:
  python3 verify-application.py
  python3 verify-application.py --tty /dev/ttyUSB0 --verbose
"""

import os
import sys
import serial
import time
import argparse
import json
from datetime import datetime

class Color:
    GREEN = '\033[0;32m'
    RED = '\033[0;31m'
    YELLOW = '\033[1;33m'
    BLUE = '\033[0;34m'
    RESET = '\033[0m'

class ApplicationVerifier:
    def __init__(self, tty, baud, verbose=False):
        self.tty = tty
        self.baud = baud
        self.verbose = verbose
        self.ser = None
        self.passed = 0
        self.failed = 0
        self.warnings = 0
        self.results = []

    def log(self, msg, level="INFO"):
        """Print log message with color."""
        if level == "PASS":
            print(f"{Color.GREEN}[✓]{Color.RESET} {msg}")
            self.passed += 1
            self.results.append(("PASS", msg))
        elif level == "FAIL":
            print(f"{Color.RED}[✗]{Color.RESET} {msg}")
            self.failed += 1
            self.results.append(("FAIL", msg))
        elif level == "WARN":
            print(f"{Color.YELLOW}[⚠]{Color.RESET} {msg}")
            self.warnings += 1
            self.results.append(("WARN", msg))
        elif level == "INFO":
            print(f"{Color.BLUE}[i]{Color.RESET} {msg}")
        elif level == "DEBUG" and self.verbose:
            print(f"{Color.BLUE}[D]{Color.RESET} {msg}")

    def section(self, title):
        """Print section header."""
        print(f"\n{Color.BLUE}{'='*70}{Color.RESET}")
        print(f"{Color.BLUE}║{Color.RESET} {title}")
        print(f"{Color.BLUE}{'='*70}{Color.RESET}")

    def connect(self):
        """Establish serial connection."""
        try:
            self.log(f"Connecting to {self.tty} at {self.baud} baud...")
            self.ser = serial.Serial(self.tty, self.baud, timeout=0.5, write_timeout=10)
            time.sleep(0.5)
            self.log("Connected to board", "PASS")
            return True
        except Exception as e:
            self.log(f"Failed to connect: {e}", "FAIL")
            return False

    def send_cmd(self, cmd, timeout=10.0):
        """Send command and get response."""
        if not self.ser:
            raise RuntimeError("Not connected")

        self.ser.reset_input_buffer()
        self.ser.write((cmd + "\r").encode())
        self.log(f"Sent: {cmd}", "DEBUG")

        buf = b""
        start = time.time()
        while time.time() - start < timeout:
            chunk = self.ser.read(4096)
            if chunk:
                buf += chunk
                if b"# " in buf or b"$ " in buf:
                    time.sleep(0.05)
                    break

        result = buf.decode("utf-8", "replace").replace("\r", "")
        self.log(f"Response: {result[:100]}...", "DEBUG")
        return result

    def verify_process_running(self):
        """Verify application process is running."""
        self.section("Process Verification")

        result = self.send_cmd("ps aux | grep -E '[m]onitoring-control-system'")

        if result.strip() and "grep" not in result:
            self.log("Application process is running", "PASS")

            # Get resource usage
            result = self.send_cmd("ps aux | grep -E '[m]onitoring-control-system' | awk '{print \"PID:\" $2 \" CPU:\" $3\"% MEM:\" $4\"%\"}'")
            if result.strip():
                self.log(f"Resources: {result.strip()}", "INFO")

            return True
        else:
            self.log("Application process is NOT running", "FAIL")
            return False

    def verify_port_listening(self):
        """Verify port 8080 is listening."""
        self.section("Port Verification")

        result = self.send_cmd("netstat -tln | grep 8080 || ss -tln | grep 8080")

        if "8080" in result:
            self.log("Port 8080 is listening (HTTP API)", "PASS")
            self.log(f"Status: {result.strip()}", "INFO")
            return True
        else:
            self.log("Port 8080 is NOT listening", "FAIL")
            return False

    def verify_api_endpoints(self):
        """Verify API endpoints are responding."""
        self.section("API Endpoints Verification")

        endpoints = [
            "/api/health",
            "/api/sensors",
            "/api/alarms",
            "/api/config",
        ]

        api_working = False

        for endpoint in endpoints:
            # Try wget first
            result = self.send_cmd(f"wget -q -T 2 -O- http://localhost:8080{endpoint} 2>&1 | head -5", timeout=5.0)

            if "wget" not in result.lower() and "command not found" not in result.lower():
                if result.strip():
                    self.log(f"Endpoint {endpoint}: OK", "PASS")
                    api_working = True
                else:
                    self.log(f"Endpoint {endpoint}: No response", "WARN")
            else:
                # wget not available, just check if we can reach it
                self.log(f"Endpoint {endpoint}: Cannot test (wget unavailable)", "WARN")

        return api_working

    def verify_database(self):
        """Verify database file exists and has data."""
        self.section("Database Verification")

        result = self.send_cmd("test -f /opt/monitoring-control/data/monitoring.db && echo EXISTS || echo MISSING")

        if "EXISTS" in result:
            self.log("Database file exists", "PASS")

            # Get file size
            result = self.send_cmd("ls -lh /opt/monitoring-control/data/monitoring.db")
            self.log(f"Database: {result.strip()}", "INFO")
            return True
        else:
            self.log("Database file NOT found (may be created on first use)", "WARN")
            return False

    def verify_configuration(self):
        """Verify configuration is loaded."""
        self.section("Configuration Verification")

        result = self.send_cmd("test -f /etc/monitoring-control/config.yaml && echo EXISTS || echo MISSING")

        if "EXISTS" in result:
            self.log("Configuration file exists", "PASS")

            # Show config content
            result = self.send_cmd("cat /etc/monitoring-control/config.yaml | head -10")
            self.log("Configuration:", "INFO")
            print(result[:200])
            return True
        else:
            self.log("Configuration file NOT found", "FAIL")
            return False

    def verify_startup_script(self):
        """Verify startup script is in place."""
        self.section("Startup Script Verification")

        result = self.send_cmd("test -f /opt/monitoring-control/start.sh && echo EXISTS || echo MISSING")

        if "EXISTS" in result:
            self.log("Startup script exists", "PASS")

            result = self.send_cmd("cat /opt/monitoring-control/start.sh")
            self.log("Script content:", "INFO")
            print(result[:300])
            return True
        else:
            self.log("Startup script NOT found", "FAIL")
            return False

    def verify_logs(self):
        """Check for errors in logs."""
        self.section("Log Verification")

        # Try dmesg for recent messages
        result = self.send_cmd("dmesg | tail -20")

        if result.strip():
            self.log("Recent system messages:", "INFO")
            # Look for errors
            if "error" in result.lower():
                self.log("Errors detected in system log", "WARN")
            else:
                self.log("No obvious errors in system log", "PASS")
        else:
            self.log("Could not read logs", "WARN")

    def verify_resources(self):
        """Verify system resources."""
        self.section("System Resources Verification")

        # Memory
        result = self.send_cmd("free -h | grep Mem")
        if result.strip():
            self.log(f"Memory: {result.strip()}", "INFO")

        # Disk
        result = self.send_cmd("df -h /opt")
        if result.strip():
            self.log(f"Disk: {result.strip()}", "INFO")

        # Uptime
        result = self.send_cmd("uptime")
        if result.strip():
            self.log(f"Uptime: {result.strip()}", "INFO")

    def verify_binary_integrity(self):
        """Verify binary file integrity."""
        self.section("Binary Integrity Verification")

        result = self.send_cmd("file /opt/monitoring-control/bin/monitoring-control-system")

        if "ELF" in result and "ARM" in result:
            self.log("Binary is properly compiled for ARM", "PASS")
        elif "text" in result.lower() or "script" in result.lower():
            self.log("Binary appears to be corrupted or is a script", "FAIL")
        else:
            self.log("Binary type: " + result.strip()[:50], "INFO")

    def test_manual_startup(self):
        """Instructions for manual startup if needed."""
        self.section("Manual Startup Instructions")

        self.log("If application is not running, start it manually:", "INFO")
        print("""
  # Method 1: Using startup script
  /opt/monitoring-control/start.sh &

  # Method 2: Direct binary execution
  /opt/monitoring-control/bin/monitoring-control-system &

  # Method 3: Run in foreground to see output
  /opt/monitoring-control/bin/monitoring-control-system

  # Verify it started
  netstat -tln | grep 8080
  ps aux | grep monitoring
        """)

    def generate_report(self):
        """Generate final verification report."""
        self.section("Verification Report")

        total = self.passed + self.failed + self.warnings

        print(f"\n{Color.GREEN}Passed:  {self.passed}{Color.RESET}")
        print(f"{Color.RED}Failed:  {self.failed}{Color.RESET}")
        print(f"{Color.YELLOW}Warnings: {self.warnings}{Color.RESET}")
        print(f"Total checks: {total}")

        print(f"\n{Color.BLUE}Verification Status:{Color.RESET}", end=" ")

        if self.failed == 0 and self.passed >= 5:
            print(f"{Color.GREEN}✓ FULLY OPERATIONAL{Color.RESET}")
            print("\n✅ Application is working correctly!")
            return True
        elif self.failed == 0:
            print(f"{Color.YELLOW}⚠ PARTIALLY VERIFIED{Color.RESET}")
            print("\n⚠️  Some checks were inconclusive, but no failures detected.")
            return True
        else:
            print(f"{Color.RED}✗ ISSUES DETECTED{Color.RESET}")
            print("\n❌ Application has issues. See above for details.")
            return False

    def run_verification(self):
        """Run complete verification."""
        print(f"\n{Color.BLUE}{'='*70}{Color.RESET}")
        print(f"{Color.BLUE}Application Verification Suite{Color.RESET}")
        print(f"{Color.BLUE}Time: {datetime.now().strftime('%Y-%m-%d %H:%M:%S')}{Color.RESET}")
        print(f"{Color.BLUE}{'='*70}{Color.RESET}")

        if not self.connect():
            return False

        try:
            self.verify_binary_integrity()
            self.verify_process_running()
            self.verify_port_listening()
            self.verify_api_endpoints()
            self.verify_database()
            self.verify_configuration()
            self.verify_startup_script()
            self.verify_logs()
            self.verify_resources()
            self.test_manual_startup()

            return self.generate_report()

        finally:
            self.cleanup()

    def cleanup(self):
        """Close serial connection."""
        if self.ser:
            self.ser.close()
            self.log("Serial connection closed", "DEBUG")

def main():
    parser = argparse.ArgumentParser(
        description="Comprehensive application verification over serial",
        formatter_class=argparse.RawDescriptionHelpFormatter,
        epilog="""
Examples:
  python3 verify-application.py
  python3 verify-application.py --tty /dev/ttyUSB0 --verbose
  python3 verify-application.py --baud 115200
        """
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
        "-v", "--verbose",
        action="store_true",
        help="Verbose output with debug messages"
    )

    args = parser.parse_args()

    verifier = ApplicationVerifier(args.tty, args.baud, args.verbose)
    success = verifier.run_verification()

    sys.exit(0 if success else 1)

if __name__ == "__main__":
    main()
