#!/usr/bin/env python3
"""
Check database status and find where it's located
"""

import os
import sys
import serial
import time
import argparse

class DatabaseChecker:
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
            self.log(f"Connecting to {self.tty}...")
            self.ser = serial.Serial(self.tty, self.baud, timeout=0.5, write_timeout=10)
            time.sleep(0.5)
            self.log("Connected", "PASS")
            return True
        except Exception as e:
            self.log(f"Failed to connect: {e}", "ERROR")
            return False

    def send_cmd(self, cmd, timeout=5.0):
        """Send command and get response."""
        self.ser.reset_input_buffer()
        self.ser.write((cmd + "\r").encode())
        self.log(f"Sent: {cmd}", "INFO")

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
        """Check database status."""
        try:
            if not self.connect():
                return False

            print("\n" + "="*70)
            print("Database Status Check")
            print("="*70 + "\n")

            # Check if /opt/monitoring-control/data exists
            self.log("Checking /opt/monitoring-control/data directory...")
            result = self.send_cmd("ls -la /opt/monitoring-control/data/")
            print(result)

            # Check config path
            self.log("\nChecking what config says about database path...")
            result = self.send_cmd("cat /etc/monitoring-control/config.yaml | grep -A2 database")
            print(result)

            # Check if database exists anywhere
            self.log("\nSearching for any .db files in /opt/...")
            result = self.send_cmd("find /opt -name '*.db' 2>/dev/null")
            if result.strip():
                print(result)
            else:
                self.log("No .db files found", "WARN")

            # Check if data directory exists
            self.log("\nChecking if data directory exists...")
            result = self.send_cmd("test -d /opt/monitoring-control/data && echo EXISTS || echo MISSING")
            if "EXISTS" in result:
                self.log("Data directory EXISTS", "PASS")
            else:
                self.log("Data directory MISSING - creating it...", "WARN")
                self.send_cmd("mkdir -p /opt/monitoring-control/data")
                self.log("Created directory", "PASS")

            # Check if application is still running
            self.log("\nChecking if application is still running...")
            result = self.send_cmd("ps aux | grep -E '[m]onitoring-control-system'")
            if "monitoring-control-system" in result:
                self.log("Application IS running", "PASS")
                # Get PID
                lines = result.split('\n')
                for line in lines:
                    if 'monitoring-control-system' in line:
                        parts = line.split()
                        if len(parts) > 1:
                            self.log(f"Process ID: {parts[1]}", "INFO")
                            break
            else:
                self.log("Application NOT running", "ERROR")
                self.log("Try restarting: /opt/monitoring-control/start.sh &", "INFO")

            # Check port
            self.log("\nChecking port 8080...")
            result = self.send_cmd("netstat -tln | grep 8080")
            if "8080" in result:
                self.log("Port 8080 is LISTENING", "PASS")
            else:
                self.log("Port 8080 is NOT listening", "ERROR")

            # Try to get API response to verify it's really running
            self.log("\nTrying to get API response (may not be available on minimal system)...")
            result = self.send_cmd("timeout 2 wget -qO- http://localhost:8080/api/health 2>/dev/null | head -5")
            if result.strip() and "wget" not in result.lower():
                self.log("API responded with:", "PASS")
                print(result[:200])
            else:
                self.log("Cannot test API (wget/curl unavailable)", "WARN")

            # Check application logs
            self.log("\nChecking /tmp for any application output...")
            result = self.send_cmd("ls -la /tmp/ | grep -i monitoring")
            if result.strip():
                print(result)
            else:
                self.log("No monitoring files in /tmp", "INFO")

            # Check dmesg for recent activity
            self.log("\nRecent system messages (dmesg)...")
            result = self.send_cmd("dmesg | tail -10")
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
        description="Check database status and location"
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

    checker = DatabaseChecker(args.tty, args.baud)
    success = checker.check()

    sys.exit(0 if success else 1)

if __name__ == "__main__":
    main()
