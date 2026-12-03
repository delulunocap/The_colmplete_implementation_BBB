#!/usr/bin/env python3
"""
Read monitoring-control database values over serial connection

Queries the SQLite database on the BeagleBone and displays:
- Sensors and their configuration
- Latest readings for each sensor
- Active alarms
- System events
- Configuration values

Usage:
  python3 read-database.py
  python3 read-database.py --tty /dev/ttyUSB0 --verbose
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
    CYAN = '\033[0;36m'
    RESET = '\033[0m'

class DatabaseReader:
    def __init__(self, tty, baud, verbose=False):
        self.tty = tty
        self.baud = baud
        self.verbose = verbose
        self.ser = None

    def log(self, msg, level="INFO"):
        """Print log message with color."""
        if level == "INFO":
            print(f"{Color.BLUE}[i]{Color.RESET} {msg}")
        elif level == "SUCCESS":
            print(f"{Color.GREEN}[✓]{Color.RESET} {msg}")
        elif level == "ERROR":
            print(f"{Color.RED}[✗]{Color.RESET} {msg}")
        elif level == "WARN":
            print(f"{Color.YELLOW}[!]{Color.RESET} {msg}")
        elif level == "DATA":
            print(msg)
        elif level == "DEBUG" and self.verbose:
            print(f"{Color.CYAN}[D]{Color.RESET} {msg}")

    def header(self, title):
        """Print section header."""
        print(f"\n{Color.CYAN}{'='*70}{Color.RESET}")
        print(f"{Color.CYAN}  {title}{Color.RESET}")
        print(f"{Color.CYAN}{'='*70}{Color.RESET}\n")

    def connect(self):
        """Establish serial connection."""
        try:
            self.log(f"Connecting to {self.tty} at {self.baud} baud...")
            self.ser = serial.Serial(self.tty, self.baud, timeout=0.5, write_timeout=10)
            time.sleep(0.5)
            self.log("Connected to board", "SUCCESS")
            return True
        except Exception as e:
            self.log(f"Failed to connect: {e}", "ERROR")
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
        self.log(f"Response length: {len(result)} chars", "DEBUG")
        return result

    def query_database(self, sql_query):
        """Execute SQL query on the board and return results."""
        # Use heredoc to send SQL query to sqlite3 (avoids quoting issues over serial)
        self.log(f"Executing query: {sql_query[:60]}...", "DEBUG")

        # Send multi-line heredoc
        self.ser.reset_input_buffer()
        self.ser.write(b"sqlite3 /opt/monitoring-control/data/monitoring.db << 'SQL_EOF'\n")
        time.sleep(0.3)

        # Send each line of the query
        for line in sql_query.split('\n'):
            self.ser.write((line + "\n").encode())
            time.sleep(0.05)

        # End heredoc
        self.ser.write(b"SQL_EOF\n")
        time.sleep(0.5)

        # Collect response until prompt
        result = b""
        start = time.time()
        while time.time() - start < 5.0:
            chunk = self.ser.read(4096)
            if chunk:
                result += chunk
                if b"# " in result or b"$ " in result:
                    break
            time.sleep(0.05)

        return result.decode("utf-8", "replace").replace("\r", "").strip()

    def parse_csv_output(self, output):
        """Parse pipe-delimited output from sqlite3."""
        if not output:
            return []

        lines = output.split('\n')
        rows = []
        for line in lines:
            if line.strip():
                # Split by pipe delimiter (default sqlite3 mode)
                parts = line.split('|')
                rows.append([p.strip() for p in parts])

        return rows

    def read_sensors(self):
        """Read all sensors from database."""
        self.header("Sensors Configuration")

        query = "SELECT id, name, type, unit, min_value, max_value, enabled, created_at FROM sensors LIMIT 100"
        result = self.query_database(query)

        if not result or "not found" in result.lower() or "no such table" in result.lower():
            self.log("Sensors table not found or empty", "WARN")
            return

        rows = self.parse_csv_output(result)

        if not rows:
            self.log("No sensors found", "WARN")
            return

        self.log(f"Found {len(rows)} sensor(s)", "SUCCESS")
        print()

        for row in rows:
            if len(row) >= 7:
                sensor_id, name, type_, unit, min_val, max_val, enabled = row[:7]
                status = "🟢 ENABLED" if enabled == "1" else "🔴 DISABLED"
                print(f"{Color.CYAN}Sensor #{sensor_id}: {name}{Color.RESET}")
                print(f"  Type: {type_}")
                print(f"  Unit: {unit}")
                print(f"  Range: {min_val} - {max_val} {unit}")
                print(f"  Status: {status}")
                print()

    def read_readings(self):
        """Read latest readings from database."""
        self.header("Latest Sensor Readings")

        # Query latest readings for each sensor
        query = """
        SELECT s.name, r.value, r.unit, r.timestamp, r.quality
        FROM readings r
        JOIN sensors s ON r.sensor_id = s.id
        ORDER BY r.timestamp DESC
        LIMIT 20
        """

        result = self.query_database(query)

        if not result or "not found" in result.lower():
            self.log("Readings table not found or empty", "WARN")
            return

        rows = self.parse_csv_output(result)

        if not rows:
            self.log("No readings found", "WARN")
            return

        self.log(f"Found {len(rows)} reading(s)", "SUCCESS")
        print()

        for row in rows:
            if len(row) >= 4:
                sensor_name, value, unit, timestamp = row[:4]
                quality = row[4] if len(row) > 4 else "OK"

                # Format value with color based on quality
                if quality == "GOOD":
                    value_str = f"{Color.GREEN}{value}{Color.RESET}"
                elif quality == "POOR":
                    value_str = f"{Color.YELLOW}{value}{Color.RESET}"
                else:
                    value_str = value

                print(f"{Color.CYAN}{sensor_name}{Color.RESET}: {value_str} {unit}")
                print(f"  Time: {timestamp}")
                print(f"  Quality: {quality}")
                print()

    def read_alarms(self):
        """Read active alarms from database."""
        self.header("Active Alarms")

        query = """
        SELECT id, source_type, severity, state, message, triggered_at, acknowledged_at
        FROM alarms
        WHERE state IN ('ACTIVE', 'ACKNOWLEDGED')
        ORDER BY triggered_at DESC
        LIMIT 50
        """

        result = self.query_database(query)

        if not result or "not found" in result.lower():
            self.log("Alarms table not found or empty", "WARN")
            return

        rows = self.parse_csv_output(result)

        if not rows:
            self.log("No active alarms", "SUCCESS")
            return

        self.log(f"Found {len(rows)} alarm(s)", "WARN")
        print()

        for row in rows:
            if len(row) >= 7:
                alarm_id, source_type, severity, state, message, triggered_at, ack_at = row[:7]

                # Color by severity
                if severity == "CRITICAL":
                    severity_color = Color.RED
                elif severity == "WARNING":
                    severity_color = Color.YELLOW
                else:
                    severity_color = Color.CYAN

                state_indicator = "🔴" if state == "ACTIVE" else "🟡"

                print(f"{severity_color}[{severity}]{Color.RESET} {state_indicator} Alarm #{alarm_id}")
                print(f"  Source: {source_type}")
                print(f"  State: {state}")
                print(f"  Message: {message}")
                print(f"  Triggered: {triggered_at}")
                if ack_at and ack_at != "None":
                    print(f"  Acknowledged: {ack_at}")
                print()

    def read_events(self):
        """Read recent system events."""
        self.header("Recent System Events")

        query = """
        SELECT id, event_type, description, severity, created_at
        FROM events
        ORDER BY created_at DESC
        LIMIT 20
        """

        result = self.query_database(query)

        if not result or "not found" in result.lower():
            self.log("Events table not found or empty", "WARN")
            return

        rows = self.parse_csv_output(result)

        if not rows:
            self.log("No events found", "WARN")
            return

        self.log(f"Found {len(rows)} event(s)", "SUCCESS")
        print()

        for row in rows:
            if len(row) >= 5:
                event_id, event_type, description, severity, created_at = row[:5]

                # Color by severity
                if severity == "ERROR":
                    severity_color = Color.RED
                elif severity == "WARN":
                    severity_color = Color.YELLOW
                else:
                    severity_color = Color.CYAN

                print(f"{severity_color}[{severity}]{Color.RESET} {event_type}")
                print(f"  Description: {description}")
                print(f"  Time: {created_at}")
                print()

    def read_config(self):
        """Read configuration values from database."""
        self.header("Stored Configuration")

        query = """
        SELECT key, value, description, updated_at
        FROM config
        ORDER BY key
        LIMIT 100
        """

        result = self.query_database(query)

        if not result or "not found" in result.lower():
            self.log("Configuration table not found or empty", "WARN")
            return

        rows = self.parse_csv_output(result)

        if not rows:
            self.log("No configuration found", "WARN")
            return

        self.log(f"Found {len(rows)} config value(s)", "SUCCESS")
        print()

        for row in rows:
            if len(row) >= 3:
                key, value, description = row[:3]
                updated_at = row[3] if len(row) > 3 else ""

                print(f"{Color.CYAN}{key}{Color.RESET}")
                print(f"  Value: {value}")
                if description and description != "None":
                    print(f"  Description: {description}")
                if updated_at and updated_at != "None":
                    print(f"  Updated: {updated_at}")
                print()

    def check_database_exists(self):
        """Check if database exists and list tables."""
        self.header("Database Check")

        # Check if file exists
        result = self.send_cmd("test -f /opt/monitoring-control/data/monitoring.db && echo EXISTS || echo MISSING")

        if "MISSING" in result:
            self.log("Database file NOT found at /opt/monitoring-control/data/monitoring.db", "WARN")
            self.log("Run the application to create it: /opt/monitoring-control/start.sh &", "INFO")
            return False

        self.log("Database file exists", "SUCCESS")

        # Get file size
        result = self.send_cmd("ls -lh /opt/monitoring-control/data/monitoring.db")
        self.log(f"File: {result.strip()}", "INFO")

        # List tables
        query = "SELECT name FROM sqlite_master WHERE type='table';"
        result = self.query_database(query)

        if not result or "not found" in result.lower():
            self.log("No tables found in database", "WARN")
            self.log("Application may still be initializing...", "INFO")
            return False

        rows = self.parse_csv_output(result)

        if not rows:
            self.log("No tables found (database may be empty)", "WARN")
            return False

        self.log(f"Found {len(rows)} table(s):", "SUCCESS")
        for row in rows:
            if row:
                print(f"  - {row[0]}")

        return True

    def get_database_stats(self):
        """Get database statistics."""
        self.header("Database Statistics")

        queries = {
            "Total Sensors": "SELECT COUNT(*) FROM sensors",
            "Total Readings": "SELECT COUNT(*) FROM readings",
            "Active Alarms": "SELECT COUNT(*) FROM alarms WHERE state='ACTIVE'",
            "Total Events": "SELECT COUNT(*) FROM events",
            "Database Size": "SELECT page_count * page_size as size FROM pragma_page_count(), pragma_page_size()",
        }

        for label, query in queries.items():
            result = self.query_database(query)
            rows = self.parse_csv_output(result)

            if rows and rows[0]:
                value = rows[0][0]

                # Format size nicely
                if label == "Database Size":
                    try:
                        size_mb = int(value) / (1024 * 1024)
                        value = f"{size_mb:.2f} MB"
                    except:
                        value = f"{value} bytes"

                print(f"{Color.CYAN}{label}{Color.RESET}: {value}")

    def show_menu(self):
        """Show interactive menu."""
        print(f"\n{Color.CYAN}Database Reader Menu:{Color.RESET}")
        print("1. View Sensors")
        print("2. View Latest Readings")
        print("3. View Active Alarms")
        print("4. View System Events")
        print("5. View Configuration")
        print("6. View Database Statistics")
        print("7. Run Custom SQL Query")
        print("8. Full Report (All Above)")
        print("0. Exit")
        print()

    def run_custom_query(self):
        """Run a custom SQL query."""
        print(f"{Color.CYAN}Enter SQL query (or 'exit' to cancel):{Color.RESET}")
        query = input("> ").strip()

        if query.lower() == "exit":
            return

        result = self.query_database(query)

        if not result:
            print(f"{Color.RED}No results{Color.RESET}")
            return

        rows = self.parse_csv_output(result)

        print(f"\n{Color.GREEN}Results:{Color.RESET}")
        for row in rows:
            print("|".join(row))
        print()

    def run_full_report(self):
        """Generate full database report."""
        self.get_database_stats()
        self.read_sensors()
        self.read_readings()
        self.read_alarms()
        self.read_events()
        self.read_config()

    def run_interactive(self):
        """Run in interactive mode."""
        while True:
            self.show_menu()
            choice = input("Select option: ").strip()

            if choice == "1":
                self.read_sensors()
            elif choice == "2":
                self.read_readings()
            elif choice == "3":
                self.read_alarms()
            elif choice == "4":
                self.read_events()
            elif choice == "5":
                self.read_config()
            elif choice == "6":
                self.get_database_stats()
            elif choice == "7":
                self.run_custom_query()
            elif choice == "8":
                self.run_full_report()
            elif choice == "0":
                print(f"{Color.GREEN}Goodbye!{Color.RESET}")
                break
            else:
                print(f"{Color.RED}Invalid option{Color.RESET}")

    def run(self, interactive=False):
        """Run database reader."""
        print(f"\n{Color.CYAN}{'='*70}{Color.RESET}")
        print(f"{Color.CYAN}Monitoring-Control Database Reader{Color.RESET}")
        print(f"{Color.CYAN}Time: {datetime.now().strftime('%Y-%m-%d %H:%M:%S')}{Color.RESET}")
        print(f"{Color.CYAN}{'='*70}{Color.RESET}")

        if not self.connect():
            return False

        try:
            # Check database first
            db_ok = self.check_database_exists()

            if not db_ok:
                self.log("", "INFO")
                self.log("Application needs to be running to initialize the database.", "WARN")
                self.log("Start it with: /opt/monitoring-control/start.sh &", "INFO")
                self.log("Then wait 5-10 seconds for tables to be created.", "INFO")
                self.log("Then run this script again.", "INFO")
                return False

            print()  # Blank line

            if interactive:
                self.run_interactive()
            else:
                self.run_full_report()

            return True

        finally:
            self.cleanup()

    def cleanup(self):
        """Close serial connection."""
        if self.ser:
            self.ser.close()
            self.log("Serial connection closed", "DEBUG")

def main():
    parser = argparse.ArgumentParser(
        description="Read monitoring-control database values over serial",
        formatter_class=argparse.RawDescriptionHelpFormatter,
        epilog="""
Examples:
  python3 read-database.py                    # Full report
  python3 read-database.py --interactive      # Interactive menu
  python3 read-database.py --verbose
  python3 read-database.py --tty /dev/ttyUSB0 --baud 115200

Default: /dev/ttyUSB0 at 115200 baud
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
        "-i", "--interactive",
        action="store_true",
        help="Interactive mode with menu"
    )
    parser.add_argument(
        "-v", "--verbose",
        action="store_true",
        help="Verbose output"
    )

    args = parser.parse_args()

    reader = DatabaseReader(args.tty, args.baud, args.verbose)
    success = reader.run(interactive=args.interactive)

    sys.exit(0 if success else 1)

if __name__ == "__main__":
    main()
