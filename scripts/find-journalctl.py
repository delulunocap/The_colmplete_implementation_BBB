#!/usr/bin/env python3
"""
Find actual location of journalctl on the board.
Diagnose why journalctl appears to exist but can't be found.
"""

import os
import sys
import time
import serial
import argparse

class JournalctlFinder:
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

    def send_cmd(self, cmd, timeout=5.0, show_output=True):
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

        if show_output:
            print(result, end='', flush=True)

        return result

    def search_journalctl(self):
        """Search for journalctl in common locations."""
        print("\n" + "="*60)
        print("SEARCHING FOR JOURNALCTL")
        print("="*60 + "\n")

        locations = [
            "/usr/bin/journalctl",
            "/bin/journalctl",
            "/usr/local/bin/journalctl",
            "/sbin/journalctl",
            "/usr/sbin/journalctl",
        ]

        found_locations = []

        for loc in locations:
            result = self.send_cmd(f"test -f {loc} && echo 'EXISTS' || echo 'NOT_FOUND'",
                                 timeout=2.0, show_output=False)
            if "EXISTS" in result:
                print(f"✓ Found: {loc}")
                found_locations.append(loc)

                # Check if executable
                result = self.send_cmd(f"test -x {loc} && echo 'EXECUTABLE' || echo 'NOT_EXECUTABLE'",
                                     timeout=2.0, show_output=False)
                if "EXECUTABLE" in result:
                    print(f"  └─ Executable: YES")
                else:
                    print(f"  └─ Executable: NO (needs chmod +x)")
            else:
                print(f"✗ Not found: {loc}")

        return found_locations

    def find_via_command(self):
        """Find via 'command' builtin."""
        print("\n" + "="*60)
        print("FIND VIA 'command' BUILTIN")
        print("="*60 + "\n")

        result = self.send_cmd("command -v journalctl || echo 'NOT_FOUND'", timeout=3.0, show_output=False)
        print(result)
        return "NOT_FOUND" not in result

    def find_via_whereis(self):
        """Find via whereis."""
        print("\n" + "="*60)
        print("FIND VIA 'whereis'")
        print("="*60 + "\n")

        result = self.send_cmd("whereis journalctl 2>/dev/null || echo 'whereis not available'",
                             timeout=3.0, show_output=False)
        print(result)

    def find_via_find(self):
        """Search filesystem for journalctl."""
        print("\n" + "="*60)
        print("SEARCH FILESYSTEM")
        print("="*60 + "\n")

        print("[INFO] Searching /usr and /bin for journalctl...")
        result = self.send_cmd("find /usr /bin /sbin -name 'journalctl' 2>/dev/null | head -10 || echo 'No results'",
                             timeout=10.0, show_output=False)
        print(result)

    def check_systemd(self):
        """Check if systemd is installed at all."""
        print("\n" + "="*60)
        print("CHECK SYSTEMD INSTALLATION")
        print("="*60 + "\n")

        print("Checking for systemd:")
        result = self.send_cmd("systemctl --version 2>/dev/null | head -1 || echo 'systemctl not found'",
                             timeout=3.0, show_output=False)
        print(result)

    def check_syslog(self):
        """Check if syslog/rsyslog is running."""
        print("\n" + "="*60)
        print("CHECK ALTERNATIVE LOGGING (syslog)")
        print("="*60 + "\n")

        # Check for syslog
        print("Checking for syslog daemon:")
        result = self.send_cmd("ps aux | grep -E 'syslogd|rsyslogd|syslog-ng' | grep -v grep || echo 'None found'",
                             timeout=3.0, show_output=False)
        print(result)

        # Check for log files
        print("\nChecking for log files:")
        log_files = ["/var/log/messages", "/var/log/syslog", "/var/log/kern.log"]
        for log_file in log_files:
            result = self.send_cmd(f"test -f {log_file} && ls -lh {log_file} || echo 'NOT_FOUND'",
                                 timeout=2.0, show_output=False)
            if "NOT_FOUND" not in result:
                print(f"✓ {log_file}")
            else:
                print(f"✗ {log_file}")

    def check_path(self):
        """Show current PATH."""
        print("\n" + "="*60)
        print("CURRENT PATH ENVIRONMENT")
        print("="*60 + "\n")

        result = self.send_cmd("echo $PATH", timeout=3.0, show_output=False)
        print("PATH=" + result)

    def show_recommendations(self, found_locations):
        """Show recommendations."""
        print("\n" + "="*60)
        print("RECOMMENDATIONS")
        print("="*60 + "\n")

        if found_locations:
            print("✓ journalctl IS installed on this system")
            print(f"  Located at: {found_locations[0]}")
            print("\nUse this command to view logs:")
            print(f"  python3 scripts/view-logs-serial-fixed.py --tty /dev/ttyUSB0 --sensor")
            print("\nIf that doesn't work, use absolute path:")
            print(f"  {found_locations[0]} -u monitoring-system.service")
        else:
            print("✗ journalctl NOT found on this system")
            print("\nAlternative methods:")
            print("  1. Use kernel logs: dmesg | tail -50")
            print("  2. Use syslog files: tail -f /var/log/syslog")
            print("  3. Capture process output: python3 scripts/view-logs-minimal.py --capture 30")
            print("\nTo install journalctl/systemd on this board:")
            print("  apt-get install systemd           # Debian/Ubuntu")
            print("  apk add busybox-openrc-service    # Alpine")
            print("  opkg install systemd              # OpenWrt")

    def cleanup(self):
        """Close serial connection."""
        if self.ser:
            self.ser.close()

def main():
    parser = argparse.ArgumentParser(
        description="Find journalctl location and diagnose logging setup"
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

    finder = JournalctlFinder(args.tty, args.baud)

    try:
        if not finder.connect():
            return 1

        print("\n[INFO] Diagnosing logging setup on board...")

        # Run all checks
        found_locations = finder.search_journalctl()
        finder.check_path()
        finder.find_via_command()
        finder.find_via_whereis()
        finder.check_systemd()
        finder.check_syslog()
        finder.show_recommendations(found_locations)

        return 0

    except Exception as e:
        print(f"[ERROR] Error: {e}")
        import traceback
        traceback.print_exc()
        return 1

    finally:
        finder.cleanup()

if __name__ == "__main__":
    sys.exit(main())
