#!/usr/bin/env python3
"""
Read database values from deployed board via serial connection.
Runs SQLite queries on the remote board and displays results locally.
"""

import os
import sys
import time
import serial
import argparse
from datetime import datetime

class SerialDatabaseReader:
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

    def send_cmd(self, cmd, timeout=None, show_output=True):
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

        if show_output and self.verbose:
            self.log(f"CMD: {cmd}", "DEBUG")

        return result

    def run_sqlite_query(self, query):
        """Run SQLite query on remote board."""
        # Escape single quotes in query
        query_escaped = query.replace("'", "'\\''")

        # Build command to run sqlite3 on remote
        db_path = "/opt/monitoring-control/data/monitoring.db"
        cmd = f"sqlite3 {db_path} \"{query}\""

        result = self.send_cmd(cmd, timeout=5.0, show_output=False)
        return result.strip()

    def show_summary(self):
        """Show database summary."""
        print("\n" + "="*60)
        print("DATABASE SUMMARY")
        print("="*60 + "\n")

        queries = [
            ("Total Sensors", "SELECT COUNT(*) FROM sensors;"),
            ("Total Readings", "SELECT COUNT(*) FROM sensor_readings;"),
            ("Active Alarms", "SELECT COUNT(*) FROM alarms WHERE is_active = 1;"),
            ("Total Events", "SELECT COUNT(*) FROM events;"),
            ("Total Rules", "SELECT COUNT(*) FROM rules;"),
        ]

        for label, query in queries:
            try:
                result = self.run_sqlite_query(query)
                count = result.split('\n')[0] if result else "0"
                print(f"{label:<20} {count}")
            except Exception as e:
                self.log(f"Query failed for {label}: {e}", "ERROR")

        # Latest reading
        try:
            query = "SELECT value, unit, timestamp FROM sensor_readings ORDER BY timestamp DESC LIMIT 1;"
            result = self.run_sqlite_query(query)
            if result and '|' not in result:  # Single value response
                parts = result.split('\n')[0].split('|') if '|' in result else result.split()
                if len(parts) >= 3:
                    print(f"\n{'Latest Reading':<20} {parts[0]} {parts[1]} at {parts[2]}")
        except Exception as e:
            if self.verbose:
                self.log(f"Could not fetch latest reading: {e}", "WARN")

    def show_sensors(self):
        """Display all sensors."""
        print("\n" + "="*60)
        print("SENSORS")
        print("="*60 + "\n")

        try:
            query = "SELECT id, name, sensor_type, address, is_active FROM sensors ORDER BY id;"
            result = self.run_sqlite_query(query)

            if not result:
                print("No sensors found")
                return

            print(f"{'ID':<5} {'Name':<20} {'Type':<15} {'Address':<10} {'Active':<10}")
            print("-" * 60)

            for line in result.split('\n'):
                if line.strip():
                    parts = line.split('|')
                    if len(parts) >= 5:
                        sensor_id, name, sensor_type, address, is_active = parts
                        active = "✓ Yes" if is_active.strip() == "1" else "✗ No"
                        print(f"{sensor_id:<5} {name:<20} {sensor_type:<15} {address:<10} {active:<10}")
        except Exception as e:
            self.log(f"Query failed: {e}", "ERROR")

    def show_readings(self, limit=50):
        """Display recent sensor readings."""
        print("\n" + "="*60)
        print(f"SENSOR READINGS (last {limit})")
        print("="*60 + "\n")

        try:
            query = f"SELECT id, sensor_id, value, unit, timestamp FROM sensor_readings ORDER BY timestamp DESC LIMIT {limit};"
            result = self.run_sqlite_query(query)

            if not result:
                print("No readings found")
                return

            print(f"{'ID':<8} {'Sensor':<8} {'Value':<15} {'Unit':<8} {'Timestamp':<19}")
            print("-" * 60)

            for line in result.split('\n'):
                if line.strip():
                    parts = line.split('|')
                    if len(parts) >= 5:
                        reading_id, sensor_id, value, unit, timestamp = parts
                        print(f"{reading_id:<8} {sensor_id:<8} {value:<15} {unit:<8} {timestamp:<19}")
        except Exception as e:
            self.log(f"Query failed: {e}", "ERROR")

    def show_alarms(self, limit=50):
        """Display recent alarms."""
        print("\n" + "="*60)
        print(f"ALARMS (last {limit})")
        print("="*60 + "\n")

        try:
            query = f"SELECT id, sensor_id, severity, message, is_active, timestamp FROM alarms ORDER BY timestamp DESC LIMIT {limit};"
            result = self.run_sqlite_query(query)

            if not result:
                print("No alarms found")
                return

            print(f"{'ID':<5} {'Sensor':<8} {'Severity':<10} {'Message':<30} {'Active':<8} {'Timestamp':<19}")
            print("-" * 90)

            for line in result.split('\n'):
                if line.strip():
                    parts = line.split('|')
                    if len(parts) >= 6:
                        alarm_id, sensor_id, severity, message, is_active, timestamp = parts
                        active = "✓" if is_active.strip() == "1" else "✗"
                        msg = message[:28] + ".." if len(message) > 30 else message
                        print(f"{alarm_id:<5} {sensor_id:<8} {severity:<10} {msg:<30} {active:<8} {timestamp:<19}")
        except Exception as e:
            self.log(f"Query failed: {e}", "ERROR")

    def show_events(self, limit=50):
        """Display recent events."""
        print("\n" + "="*60)
        print(f"EVENTS (last {limit})")
        print("="*60 + "\n")

        try:
            query = f"SELECT id, event_type, description, timestamp FROM events ORDER BY timestamp DESC LIMIT {limit};"
            result = self.run_sqlite_query(query)

            if not result:
                print("No events found")
                return

            print(f"{'ID':<8} {'Type':<20} {'Description':<35} {'Timestamp':<19}")
            print("-" * 85)

            for line in result.split('\n'):
                if line.strip():
                    parts = line.split('|')
                    if len(parts) >= 4:
                        event_id, event_type, description, timestamp = parts
                        desc = description[:33] + ".." if len(description) > 35 else description
                        print(f"{event_id:<8} {event_type:<20} {desc:<35} {timestamp:<19}")
        except Exception as e:
            self.log(f"Query failed: {e}", "ERROR")

    def show_rules(self):
        """Display all rules."""
        print("\n" + "="*60)
        print("RULES")
        print("="*60 + "\n")

        try:
            query = "SELECT id, name, sensor_id, condition, action, is_enabled FROM rules ORDER BY id;"
            result = self.run_sqlite_query(query)

            if not result:
                print("No rules found")
                return

            print(f"{'ID':<5} {'Name':<20} {'Sensor':<8} {'Condition':<15} {'Action':<20} {'Enabled':<10}")
            print("-" * 90)

            for line in result.split('\n'):
                if line.strip():
                    parts = line.split('|')
                    if len(parts) >= 6:
                        rule_id, name, sensor_id, condition, action, is_enabled = parts
                        enabled = "✓ Yes" if is_enabled.strip() == "1" else "✗ No"
                        print(f"{rule_id:<5} {name:<20} {sensor_id:<8} {condition:<15} {action:<20} {enabled:<10}")
        except Exception as e:
            self.log(f"Query failed: {e}", "ERROR")

    def cleanup(self):
        """Close serial connection."""
        if self.ser:
            self.ser.close()
            self.log("Connection closed")

def main():
    parser = argparse.ArgumentParser(
        description="Read database values from deployed board via serial",
        formatter_class=argparse.RawDescriptionHelpFormatter,
        epilog="""
Examples:
  python3 read-db-serial.py --tty /dev/ttyUSB0 --summary
  python3 read-db-serial.py --tty /dev/ttyUSB0 --sensors
  python3 read-db-serial.py --tty /dev/ttyUSB0 --readings
  python3 read-db-serial.py --tty /dev/ttyUSB0 --readings 100
  python3 read-db-serial.py --tty /dev/ttyUSB0 --alarms
  python3 read-db-serial.py --tty /dev/ttyUSB0 --events
  python3 read-db-serial.py --tty /dev/ttyUSB0 --rules
  python3 read-db-serial.py --tty /dev/ttyUSB0 --all
        """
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
        "--summary",
        action="store_true",
        help="Show database summary"
    )
    parser.add_argument(
        "--sensors",
        action="store_true",
        help="Show all sensors"
    )
    parser.add_argument(
        "--readings",
        nargs="?",
        const=50,
        type=int,
        help="Show recent readings (default: 50)"
    )
    parser.add_argument(
        "--alarms",
        action="store_true",
        help="Show recent alarms"
    )
    parser.add_argument(
        "--events",
        action="store_true",
        help="Show recent events"
    )
    parser.add_argument(
        "--rules",
        action="store_true",
        help="Show all rules"
    )
    parser.add_argument(
        "--all",
        action="store_true",
        help="Show all data"
    )
    parser.add_argument(
        "-v", "--verbose",
        action="store_true",
        help="Verbose output"
    )

    args = parser.parse_args()

    reader = SerialDatabaseReader(args.tty, args.baud, args.verbose)

    try:
        if not reader.connect():
            return 1

        # Default to summary if no options
        if not any([args.summary, args.sensors, args.readings is not None,
                   args.alarms, args.events, args.rules, args.all]):
            args.summary = True

        if args.summary or args.all:
            reader.show_summary()

        if args.sensors or args.all:
            reader.show_sensors()

        if args.readings is not None or args.all:
            limit = args.readings if args.readings is not None else 50
            reader.show_readings(limit=limit)

        if args.alarms or args.all:
            reader.show_alarms()

        if args.events or args.all:
            reader.show_events()

        if args.rules or args.all:
            reader.show_rules()

        return 0

    except Exception as e:
        reader.log(f"Error: {e}", "ERROR")
        if args.verbose:
            import traceback
            traceback.print_exc()
        return 1

    finally:
        reader.cleanup()

if __name__ == "__main__":
    sys.exit(main())
