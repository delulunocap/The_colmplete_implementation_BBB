#!/usr/bin/env python3
"""
Check database status on deployed board.
Finds where the database actually is and shows its status.
"""

import os
import sys
import time
import serial
import argparse

class DatabaseStatusChecker:
    def __init__(self, tty, baud, verbose=False):
        self.tty = tty
        self.baud = baud
        self.verbose = verbose
        self.ser = None

    def log(self, msg, level="INFO"):
        prefix = f"[{level}]"
        print(f"{prefix} {msg}", flush=True)

    def connect(self):
        """Establish serial connection."""
        try:
            self.log(f"Connecting to {self.tty} at {self.baud} baud...")
            self.ser = serial.Serial(self.tty, self.baud, timeout=1.0, write_timeout=10)
            time.sleep(0.5)
            self.log("Connected to board")
            return True
        except Exception as e:
            self.log(f"Failed to connect: {e}", "ERROR")
            return False

    def send_cmd(self, cmd, timeout=None, show_output=False):
        """Send command and wait for response."""
        if not self.ser:
            raise RuntimeError("Not connected")

        if timeout is None:
            timeout = 10.0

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

        if show_output:
            print(result, end='', flush=True)

        return result.strip()

    def check_db_locations(self):
        """Check common database locations."""
        print("\n" + "="*60)
        print("CHECKING DATABASE LOCATIONS")
        print("="*60 + "\n")

        locations = [
            "/var/lib/monitoring-control/system.db",
            "/opt/monitoring-control/data/monitoring.db",
            "/opt/monitoring-control/monitoring.db",
            "/tmp/monitoring.db",
            "/var/tmp/monitoring.db",
        ]

        found_dbs = []

        for loc in locations:
            result = self.send_cmd(f"test -f {loc} && echo 'EXISTS' || echo 'NOT_FOUND'", timeout=2.0)
            if "EXISTS" in result:
                # Get file size
                size_result = self.send_cmd(f"ls -lh {loc} | awk '{{print $5, $9}}'", timeout=2.0)
                self.log(f"✓ Found: {loc} ({size_result})", "INFO")
                found_dbs.append(loc)
            else:
                self.log(f"✗ Not found: {loc}", "INFO")

        return found_dbs

    def check_config_yaml(self):
        """Check what config.yaml specifies."""
        print("\n" + "="*60)
        print("DATABASE PATH IN config.yaml")
        print("="*60 + "\n")

        result = self.send_cmd("cat /opt/monitoring-control/config/config.yaml 2>/dev/null | grep -A 2 'database:' || echo 'Config not found'", timeout=5.0)
        print(result)

    def check_app_running(self):
        """Check if application is running."""
        print("\n" + "="*60)
        print("APPLICATION STATUS")
        print("="*60 + "\n")

        # Check process
        result = self.send_cmd("ps aux | grep -E 'monitoring-control-system|monitoring' | grep -v grep || echo 'No process found'", timeout=3.0)
        print(result)

    def check_data_directory(self):
        """Check /var/lib/monitoring-control directory."""
        print("\n" + "="*60)
        print("DATA DIRECTORY STATUS")
        print("="*60 + "\n")

        result = self.send_cmd("ls -la /var/lib/monitoring-control/ 2>/dev/null || echo 'Directory does not exist'", timeout=3.0)
        print(result)

    def check_opt_directory(self):
        """Check /opt/monitoring-control directory."""
        print("\n" + "="*60)
        print("INSTALLATION DIRECTORY STATUS")
        print("="*60 + "\n")

        result = self.send_cmd("ls -la /opt/monitoring-control/ 2>/dev/null || echo 'Directory does not exist'", timeout=3.0)
        print(result)

    def check_systemd_service(self):
        """Check systemd service status."""
        print("\n" + "="*60)
        print("SYSTEMD SERVICE STATUS")
        print("="*60 + "\n")

        result = self.send_cmd("systemctl status monitoring-system.service 2>&1 | head -20 || echo 'systemctl not available'", timeout=5.0)
        print(result)

    def check_sqlite_tables(self, db_path):
        """Check tables in database."""
        print("\n" + "="*60)
        print(f"DATABASE SCHEMA: {db_path}")
        print("="*60 + "\n")

        result = self.send_cmd(f"sqlite3 {db_path} '.tables' 2>/dev/null || echo 'Error querying database'", timeout=3.0)
        print(result)

    def show_recommendations(self, found_dbs):
        """Show recommendations based on findings."""
        print("\n" + "="*60)
        print("RECOMMENDATIONS")
        print("="*60 + "\n")

        if found_dbs:
            print(f"✓ Database found at: {found_dbs[0]}")
            print(f"\nUse this command to read data:")
            print(f"  python3 scripts/read-db-serial.py --tty /dev/ttyUSB0 --db {found_dbs[0]} --sensors")
        else:
            print("✗ No database found on board")
            print("\nPossible reasons:")
            print("  1. Application has not been deployed")
            print("  2. Application has not been started")
            print("  3. Application has not run long enough to create database")
            print("\nNext steps:")
            print("  1. Deploy the application:")
            print("     python3 scripts/deploy-to-board.py --tty /dev/ttyUSB0 --service --start")
            print("  2. Wait 30+ seconds for startup")
            print("  3. Run this diagnostic again")

    def cleanup(self):
        """Close serial connection."""
        if self.ser:
            self.ser.close()
            self.log("Connection closed")

def main():
    parser = argparse.ArgumentParser(
        description="Check database status on deployed board"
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
    parser.add_argument(
        "-v", "--verbose",
        action="store_true",
        help="Verbose output"
    )

    args = parser.parse_args()

    checker = DatabaseStatusChecker(args.tty, args.baud, args.verbose)

    try:
        if not checker.connect():
            return 1

        # Run all checks
        found_dbs = checker.check_db_locations()
        checker.check_config_yaml()
        checker.check_app_running()
        checker.check_data_directory()
        checker.check_opt_directory()
        checker.check_systemd_service()

        # If database found, show its schema
        if found_dbs:
            checker.check_sqlite_tables(found_dbs[0])

        # Show recommendations
        checker.show_recommendations(found_dbs)

        return 0

    except Exception as e:
        checker.log(f"Error: {e}", "ERROR")
        if args.verbose:
            import traceback
            traceback.print_exc()
        return 1

    finally:
        checker.cleanup()

if __name__ == "__main__":
    sys.exit(main())
