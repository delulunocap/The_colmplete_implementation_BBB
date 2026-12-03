#!/usr/bin/env python3
"""
Serial-Based Deployment Diagnostics for monitoring-control system

Connects over /dev/ttyUSB0 and checks:
- Binary integrity and type
- Service status
- Process running
- Logs and errors
- Database
- Configuration
- Performance metrics

Usage:
  python3 diagnose-serial.py
  python3 diagnose-serial.py --tty /dev/ttyUSB0 --baud 115200
"""

import os
import sys
import serial
import time
import argparse

# Colors for output
class Color:
    GREEN = '\033[0;32m'
    RED = '\033[0;31m'
    YELLOW = '\033[1;33m'
    BLUE = '\033[0;34m'
    RESET = '\033[0m'

class SerialDiagnostic:
    def __init__(self, tty, baud, verbose=False):
        self.tty = tty
        self.baud = baud
        self.verbose = verbose
        self.ser = None
        self.passed = 0
        self.failed = 0
        self.warnings = 0

    def log(self, msg, level="INFO"):
        """Print log message with color."""
        if level == "PASS":
            print(f"{Color.GREEN}[✓]{Color.RESET} {msg}")
            self.passed += 1
        elif level == "FAIL":
            print(f"{Color.RED}[✗]{Color.RESET} {msg}")
            self.failed += 1
        elif level == "WARN":
            print(f"{Color.YELLOW}[⚠]{Color.RESET} {msg}")
            self.warnings += 1
        elif level == "INFO":
            print(f"{Color.BLUE}[i]{Color.RESET} {msg}")
        elif level == "DEBUG" and self.verbose:
            print(f"{Color.BLUE}[D]{Color.RESET} {msg}")
        else:
            print(msg)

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
            self.log("Connected to serial port", "PASS")
            return True
        except Exception as e:
            self.log(f"Failed to connect: {e}", "FAIL")
            return False

    def send_cmd(self, cmd, timeout=10.0, check_prompt=True):
        """Send command and wait for response."""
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
                if check_prompt and (b"# " in buf or b"$ " in buf or b"# \r" in buf):
                    time.sleep(0.05)
                    break

        result = buf.decode("utf-8", "replace").replace("\r", "")
        self.log(f"Response: {result[:100]}...", "DEBUG")
        return result

    def check_connectivity(self):
        """Check board connectivity."""
        self.section("Board Connectivity")

        try:
            result = self.send_cmd("echo OK", timeout=3.0)
            if "OK" in result:
                self.log("Board is responding", "PASS")
                return True
            else:
                self.log("Board not responding properly", "FAIL")
                return False
        except Exception as e:
            self.log(f"Connection error: {e}", "FAIL")
            return False

    def check_binary(self):
        """Check binary file."""
        self.section("Binary Verification")

        # Check if binary exists
        result = self.send_cmd("test -f /opt/monitoring-control/bin/monitoring-control-system && echo EXISTS || echo MISSING")
        if "MISSING" in result:
            self.log("Binary file not found at /opt/monitoring-control/bin/monitoring-control-system", "FAIL")
            return False
        self.log("Binary file exists", "PASS")

        # Check file type
        result = self.send_cmd("file /opt/monitoring-control/bin/monitoring-control-system")
        self.log(f"Binary info: {result.strip()}", "INFO")

        if "ELF" in result and "ARM" in result:
            self.log("Binary is correctly compiled for ARM", "PASS")
            return True
        elif "script" in result.lower() or "text" in result.lower():
            self.log("⚠️  CRITICAL: Binary is corrupted! It's being read as text/script, not ELF!", "FAIL")
            self.log("This likely means the serial transfer was corrupted", "INFO")
            self.log("SOLUTION: Redeploy the package using deploy-serial.py", "INFO")
            return False
        else:
            self.log("Binary type unclear", "WARN")
            return True

    def check_service(self):
        """Check service status."""
        self.section("Service Status")

        result = self.send_cmd("systemctl is-active monitoring-control")
        is_active = "active" in result.lower()

        if is_active:
            self.log("Service is ACTIVE", "PASS")
        else:
            self.log("Service is NOT active", "FAIL")

        # Get more details
        result = self.send_cmd("systemctl status monitoring-control")
        self.log(f"Full status:\n{result}", "INFO")

        return is_active

    def check_process(self):
        """Check if process is running."""
        self.section("Process Status")

        result = self.send_cmd("ps aux | grep -E '[m]onitoring-control-system'")

        if result.strip() and "grep" not in result:
            self.log("Process is running", "PASS")
            self.log(f"Process info:\n{result}", "INFO")

            # Get resource usage
            result = self.send_cmd("ps aux | grep -E '[m]onitoring-control-system' | awk '{print \"CPU:\", $3\"% Memory:\", $4\"%\"}'")
            if result.strip():
                self.log(f"Resources: {result.strip()}", "INFO")

            return True
        else:
            self.log("Process is NOT running", "FAIL")
            return False

    def check_logs(self):
        """Check systemd logs."""
        self.section("Service Logs")

        result = self.send_cmd("journalctl -u monitoring-control -n 10 --no-pager", timeout=15.0)

        if result.strip():
            self.log("Recent logs:", "INFO")
            print(result)

            if "error" in result.lower() or "failed" in result.lower():
                self.log("Errors detected in logs", "WARN")
                return False
            else:
                self.log("No obvious errors in logs", "PASS")
                return True
        else:
            self.log("No logs available", "WARN")
            return False

    def check_api(self):
        """Check API endpoint."""
        self.section("API Connectivity")

        # Try curl
        result = self.send_cmd("curl -s -m 2 http://localhost:8080/api/health | head -20", timeout=5.0)

        if result.strip() and "curl" not in result.lower():
            self.log("API is responding", "PASS")
            self.log(f"Response: {result[:100]}", "INFO")
            return True
        else:
            # Try wget
            result = self.send_cmd("wget -q -O- -T 2 http://localhost:8080/api/health | head -20", timeout=5.0)
            if result.strip() and "wget" not in result.lower():
                self.log("API is responding (via wget)", "PASS")
                self.log(f"Response: {result[:100]}", "INFO")
                return True
            else:
                self.log("API not responding - tools may not be available on board", "WARN")

                # Check if port is listening
                result = self.send_cmd("ss -tlnp 2>/dev/null | grep 8080 || netstat -tlnp 2>/dev/null | grep 8080")
                if "8080" in result:
                    self.log("Port 8080 is listening", "PASS")
                    return True
                else:
                    self.log("Port 8080 is NOT listening", "FAIL")
                    return False

    def check_database(self):
        """Check database file."""
        self.section("Database")

        result = self.send_cmd("test -f /opt/monitoring-control/data/monitoring.db && echo EXISTS || echo MISSING")

        if "EXISTS" in result:
            self.log("Database file exists", "PASS")

            # Check size
            result = self.send_cmd("ls -lh /opt/monitoring-control/data/monitoring.db")
            self.log(f"Database: {result.strip()}", "INFO")
            return True
        else:
            self.log("Database file not found", "WARN")
            return False

    def check_config(self):
        """Check configuration files."""
        self.section("Configuration")

        result = self.send_cmd("ls /etc/monitoring-control/ 2>/dev/null || echo 'Config dir not found'")

        if "config" in result.lower() and "not found" not in result.lower():
            self.log("Configuration files present", "PASS")
            return True
        else:
            self.log("Configuration may be missing", "WARN")
            return False

    def check_resources(self):
        """Check disk and memory."""
        self.section("System Resources")

        # Disk space
        result = self.send_cmd("df /opt -h | tail -1")
        if result.strip():
            self.log(f"Disk usage: {result.strip()}", "INFO")

        # Memory
        result = self.send_cmd("free -h | grep Mem")
        if result.strip():
            self.log(f"Memory: {result.strip()}", "INFO")

    def diagnose_issues(self):
        """Diagnose common problems."""
        self.section("Issue Diagnosis")

        # Check binary corruption
        result = self.send_cmd("file /opt/monitoring-control/bin/monitoring-control-system | grep -i 'script\\|text'")
        if result.strip() and "text" in result.lower():
            self.log("🚨 ISSUE: Binary is corrupted (is text, not ELF)", "FAIL")
            self.log("CAUSE: Serial transfer likely failed or was incomplete", "INFO")
            self.log("FIX: Run redeployment:", "INFO")
            self.log("  python3 scripts/deploy-serial.py --package monitoring-control-beaglebone.tar.gz --test", "INFO")
            return False

        # Check service enabled
        result = self.send_cmd("systemctl is-enabled monitoring-control")
        if "enabled" not in result.lower():
            self.log("Service not enabled for auto-start", "WARN")
            self.log("FIX: Run: systemctl enable monitoring-control", "INFO")

        # Check if process should be running
        result = self.send_cmd("systemctl status monitoring-control | grep -i 'active\\|failed'")
        if "failed" in result.lower():
            self.log("Service has FAILED status", "FAIL")
            self.log("Check logs above for details", "INFO")
            return False

        return True

    def print_summary(self):
        """Print diagnostic summary."""
        self.section("Diagnostic Summary")

        total = self.passed + self.failed + self.warnings
        print(f"\n{Color.GREEN}Passed:  {self.passed}{Color.RESET}")
        print(f"{Color.RED}Failed:  {self.failed}{Color.RESET}")
        print(f"{Color.YELLOW}Warnings: {self.warnings}{Color.RESET}")
        print(f"Total checks: {total}")

        print(f"\n{Color.BLUE}Overall Status:{Color.RESET}", end=" ")

        if self.failed == 0:
            print(f"{Color.GREEN}✓ HEALTHY{Color.RESET}")
            print("\n✅ Your system is running correctly!")
            return True
        elif self.failed <= 2:
            print(f"{Color.YELLOW}⚠ ISSUES DETECTED{Color.RESET}")
            print("\n⚠️  There are issues that need fixing (see above)")
            return False
        else:
            print(f"{Color.RED}✗ CRITICAL ISSUES{Color.RESET}")
            print("\n🚨 Critical problems detected. See recommendations above.")
            return False

    def run_full_diagnostic(self):
        """Run all diagnostics."""
        print(f"\n{Color.BLUE}{'='*70}{Color.RESET}")
        print(f"{Color.BLUE}Monitoring-Control Serial Diagnostic{Color.RESET}")
        print(f"{Color.BLUE}Port: {self.tty} @ {self.baud} baud{Color.RESET}")
        print(f"{Color.BLUE}{'='*70}{Color.RESET}")

        if not self.connect():
            return False

        try:
            if not self.check_connectivity():
                return False

            self.check_binary()
            self.check_service()
            self.check_process()
            self.check_logs()
            self.check_api()
            self.check_database()
            self.check_config()
            self.check_resources()
            self.diagnose_issues()

            return self.print_summary()

        finally:
            self.cleanup()

    def cleanup(self):
        """Close serial connection."""
        if self.ser:
            self.ser.close()
            self.log("Serial connection closed", "DEBUG")

def main():
    parser = argparse.ArgumentParser(
        description="Serial-based diagnostics for monitoring-control deployment",
        formatter_class=argparse.RawDescriptionHelpFormatter,
        epilog="""
Examples:
  python3 diagnose-serial.py
  python3 diagnose-serial.py --tty /dev/ttyUSB0
  python3 diagnose-serial.py --tty /dev/ttyUSB1 --baud 115200 -v

Default: /dev/ttyUSB0 at 115200 baud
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

    diagnostic = SerialDiagnostic(args.tty, args.baud, args.verbose)
    success = diagnostic.run_full_diagnostic()

    sys.exit(0 if success else 1)

if __name__ == "__main__":
    main()
