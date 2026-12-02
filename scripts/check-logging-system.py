#!/usr/bin/env python3
"""
Check what logging systems are available on the board.
"""

import os
import sys
import time
import serial
import argparse

class LoggingSystemChecker:
    def __init__(self, tty, baud):
        self.tty = tty
        self.baud = baud
        self.ser = None

    def connect(self):
        """Establish serial connection."""
        try:
            print(f"[INFO] Connecting to {self.tty} at {self.baud} baud...")
            self.ser = serial.Serial(self.tty, self.baud, timeout=1.0, write_timeout=10)
            time.sleep(0.5)
            print("[INFO] Connected to board")
            return True
        except Exception as e:
            print(f"[ERROR] Failed to connect: {e}")
            return False

    def send_cmd(self, cmd, timeout=5.0):
        """Send command and return output."""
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
            except:
                pass

        result = buf.decode("utf-8", "replace").replace("\r", "")
        return result

    def check_systemd(self):
        """Check if systemd/journalctl is available."""
        print("\n" + "="*60)
        print("Checking systemd/journalctl...")
        print("="*60)

        result = self.send_cmd("which journalctl", timeout=3.0)
        if "journalctl" in result and "not found" not in result:
            print("✓ journalctl found")
            return True
        else:
            print("✗ journalctl NOT found (systemd not available)")
            return False

    def check_syslog(self):
        """Check if syslog is available."""
        print("\n" + "="*60)
        print("Checking syslog...")
        print("="*60)

        # Check for syslog daemon
        result = self.send_cmd("which syslogd || which rsyslogd || which syslog-ng", timeout=3.0)
        if "not found" not in result or "/" in result:
            print("✓ Syslog daemon found:")
            print(result[:200])
            return True
        else:
            print("✗ No syslog daemon found")
            return False

    def check_dmesg(self):
        """Check if dmesg is available."""
        print("\n" + "="*60)
        print("Checking dmesg...")
        print("="*60)

        result = self.send_cmd("which dmesg", timeout=3.0)
        if "dmesg" in result and "not found" not in result:
            print("✓ dmesg found")
            return True
        else:
            print("✗ dmesg NOT found")
            return False

    def check_syslog_files(self):
        """Check for syslog files."""
        print("\n" + "="*60)
        print("Checking syslog files...")
        print("="*60)

        log_files = [
            "/var/log/messages",
            "/var/log/syslog",
            "/var/log/kern.log",
            "/var/log/app.log",
            "/var/log/monitoring-system.log"
        ]

        found = False
        for log_file in log_files:
            result = self.send_cmd(f"ls -la {log_file} 2>/dev/null || echo 'NOT_FOUND'", timeout=3.0)
            if "NOT_FOUND" not in result:
                print(f"✓ Found: {log_file}")
                found = True
            else:
                print(f"✗ Not found: {log_file}")

        return found

    def check_dmesg_logs(self):
        """Check kernel logs via dmesg."""
        print("\n" + "="*60)
        print("Kernel logs (dmesg - last 20 lines)...")
        print("="*60)

        result = self.send_cmd("dmesg | tail -20", timeout=5.0)
        print(result[:500])
        return True

    def check_running_process(self):
        """Check if monitoring process is running."""
        print("\n" + "="*60)
        print("Checking running process...")
        print("="*60)

        result = self.send_cmd("ps aux | grep monitoring-control-system | grep -v grep", timeout=3.0)
        if "monitoring-control-system" in result:
            print("✓ Process is running:")
            print(result[:300])
            return True
        else:
            print("✗ Process not running")
            return False

    def check_stderr_stdout(self):
        """Check if application logs to stdout/stderr."""
        print("\n" + "="*60)
        print("Checking stdout/stderr capture...")
        print("="*60)

        result = self.send_cmd("systemctl status monitoring-system.service 2>/dev/null | head -20 || echo 'systemd not available'", timeout=3.0)

        if "systemd not available" not in result:
            print("✓ Service info available:")
            print(result[:300])
        else:
            print("⚠ systemd not available, trying alternative...")
            result = self.send_cmd("ps aux | grep monitoring", timeout=3.0)
            print(result[:300])

        return True

    def suggest_solutions(self):
        """Suggest logging solutions based on what's available."""
        print("\n" + "="*60)
        print("RECOMMENDED SOLUTIONS")
        print("="*60)

        print("\n1. DIRECT STDOUT/STDERR CAPTURE")
        print("   Start application in foreground and capture output:")
        print("   /opt/monitoring-control/bin/monitoring-control-system > app.log 2>&1")
        print("")

        print("2. REDIRECT TO FILE")
        print("   Run application with output redirection:")
        print("   /opt/monitoring-control/bin/monitoring-control-system >> /tmp/monitoring.log 2>&1 &")
        print("")

        print("3. KERNEL LOGS")
        print("   View kernel logs (if available):")
        print("   dmesg | tail -50")
        print("")

        print("4. CUSTOM FILE LOGGING")
        print("   Configure application to write logs to a file:")
        print("   Export: LOG_FILE=/tmp/monitoring.log")
        print("   Then: tail -f /tmp/monitoring.log")
        print("")

        print("5. SERIAL CONSOLE CAPTURE")
        print("   Capture serial output directly with script:")
        print("   screen /dev/ttyUSB0 115200")
        print("")

    def run_checks(self):
        """Run all checks."""
        print("\n" + "="*60)
        print("LOGGING SYSTEM COMPATIBILITY CHECK")
        print("="*60)

        checks = {
            "systemd/journalctl": self.check_systemd(),
            "syslog": self.check_syslog(),
            "dmesg": self.check_dmesg(),
            "syslog files": self.check_syslog_files(),
            "running process": self.check_running_process(),
        }

        print("\n" + "="*60)
        print("RESULTS SUMMARY")
        print("="*60)

        for check, result in checks.items():
            status = "✓ Available" if result else "✗ Not available"
            print(f"{check:.<40} {status}")

        # Show kernel logs if dmesg is available
        if checks.get("dmesg"):
            self.check_dmesg_logs()

        # Check process and stderr
        self.check_stderr_stdout()

        # Suggest solutions
        self.suggest_solutions()

    def cleanup(self):
        """Close serial connection."""
        if self.ser:
            self.ser.close()
            print("[INFO] Connection closed")

def main():
    parser = argparse.ArgumentParser(
        description="Check logging system availability on board"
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

    checker = LoggingSystemChecker(args.tty, args.baud)

    try:
        if not checker.connect():
            return 1

        checker.run_checks()
        return 0

    except Exception as e:
        print(f"[ERROR] Error: {e}")
        return 1

    finally:
        checker.cleanup()

if __name__ == "__main__":
    sys.exit(main())
