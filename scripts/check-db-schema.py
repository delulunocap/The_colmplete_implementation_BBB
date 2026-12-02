#!/usr/bin/env python3
"""
Check database schema and content on deployed board.
Shows which tables exist, their structure, and data counts.
"""

import os
import sys
import time
import serial
import argparse

class DatabaseSchemaChecker:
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

    def run_sqlite_query(self, db_path, query):
        """Run SQLite query on remote board."""
        cmd = f"sqlite3 {db_path} \"{query}\""
        return self.send_cmd(cmd, timeout=5.0)

    def find_database(self):
        """Find the actual database location."""
        locations = [
            "/var/lib/monitoring-control/system.db",
            "/opt/monitoring-control/data/monitoring.db",
            "/opt/monitoring-control/monitoring.db",
        ]

        for loc in locations:
            result = self.send_cmd(f"test -f {loc} && echo 'EXISTS' || echo 'NOT_FOUND'", timeout=2.0)
            if "EXISTS" in result:
                return loc

        return None

    def check_tables(self, db_path):
        """Check what tables exist and their row counts."""
        print("\n" + "="*70)
        print("DATABASE TABLES & ROW COUNTS")
        print("="*70 + "\n")

        tables_query = "SELECT name FROM sqlite_master WHERE type='table' ORDER BY name;"
        result = self.run_sqlite_query(db_path, tables_query)

        if not result or "Error" in result:
            self.log(f"Failed to query tables: {result}", "ERROR")
            return []

        tables = [line.strip() for line in result.split('\n') if line.strip()]

        if not tables:
            self.log("No tables found in database", "WARN")
            return []

        print(f"{'Table Name':<25} {'Row Count':<15} {'Size'}")
        print("-" * 70)

        for table in tables:
            count_query = f"SELECT COUNT(*) FROM {table};"
            count_result = self.run_sqlite_query(db_path, count_query)
            count = count_result.split('\n')[0] if count_result else "0"

            size_query = f"SELECT page_count * page_size as size FROM pragma_page_count(), pragma_page_size() WHERE tbl_name='{table}';"

            print(f"{table:<25} {count:<15} bytes")

        return tables

    def check_table_schema(self, db_path, table_name):
        """Check schema of a specific table."""
        print(f"\n{'='*70}")
        print(f"TABLE SCHEMA: {table_name}")
        print("="*70 + "\n")

        schema_query = f"PRAGMA table_info({table_name});"
        result = self.run_sqlite_query(db_path, schema_query)

        print(f"{'Column':<25} {'Type':<15} {'Not Null':<10}")
        print("-" * 50)

        for line in result.split('\n'):
            if line.strip():
                parts = line.split('|')
                if len(parts) >= 3:
                    col_num, col_name, col_type = parts[0], parts[1], parts[2]
                    not_null = "Yes" if len(parts) > 3 and parts[3] == "1" else "No"
                    print(f"{col_name:<25} {col_type:<15} {not_null:<10}")

    def check_sample_data(self, db_path, table_name, limit=5):
        """Show sample data from a table."""
        print(f"\n{'='*70}")
        print(f"SAMPLE DATA: {table_name} (first {limit} rows)")
        print("="*70 + "\n")

        query = f"SELECT * FROM {table_name} LIMIT {limit};"
        result = self.run_sqlite_query(db_path, query)

        if not result:
            print(f"[No data in {table_name}]")
        else:
            print(result)

    def show_diagnostic(self, db_path, tables):
        """Show diagnostic summary."""
        print("\n" + "="*70)
        print("DIAGNOSTIC SUMMARY")
        print("="*70 + "\n")

        # Check if each expected table exists
        expected_tables = [
            "sensors",
            "sensor_readings",
            "alarms",
            "events",
            "rules",
            "runtime_config"
        ]

        print("Expected Tables:")
        for table in expected_tables:
            if table in tables:
                print(f"  ✓ {table}")
            else:
                print(f"  ✗ {table} (MISSING)")

        # Check row counts for key tables
        print("\nData Status:")
        for table in ["sensors", "sensor_readings", "alarms", "events"]:
            if table in tables:
                count_query = f"SELECT COUNT(*) FROM {table};"
                count_result = self.run_sqlite_query(db_path, count_query)
                count = count_result.split('\n')[0] if count_result else "0"

                if count == "0":
                    print(f"  ⚠ {table:<20} Empty")
                else:
                    print(f"  ✓ {table:<20} {count} rows")

    def show_recommendations(self, db_path, tables):
        """Show recommendations."""
        print("\n" + "="*70)
        print("RECOMMENDATIONS")
        print("="*70 + "\n")

        # Check if sensors table is empty
        if "sensors" in tables:
            count_query = "SELECT COUNT(*) FROM sensors;"
            count_result = self.run_sqlite_query(db_path, count_query)
            count = count_result.split('\n')[0] if count_result else "0"

            if count == "0":
                print("⚠ No sensors configured in database")
                print("\nTo add sensors manually:")
                print("  ssh root@board \"sqlite3 /var/lib/monitoring-control/system.db\"")
                print("  > INSERT INTO sensors (name, sensor_type, address, is_active)")
                print("    VALUES ('BH1750 Light', 'light', '0x23', 1);")
                print("\nOr configure sensors via REST API:")
                print("  curl -X POST http://board:8080/api/v1/sensors \\")
                print("    -H 'Content-Type: application/json' \\")
                print("    -d '{\"name\":\"BH1750\",\"type\":\"light\",\"address\":\"0x23\"}'")
                return

        if "sensor_readings" in tables:
            count_query = "SELECT COUNT(*) FROM sensor_readings;"
            count_result = self.run_sqlite_query(db_path, count_query)
            count = count_result.split('\n')[0] if count_result else "0"

            if count == "0":
                print("⚠ No sensor readings recorded yet")
                print("\nData will be recorded once:")
                print("  1. Sensors are configured")
                print("  2. Application is running")
                print("  3. Sensors are polled (default: every 1 second)")
                return

        print("✓ Database is properly initialized and has data")

    def cleanup(self):
        """Close serial connection."""
        if self.ser:
            self.ser.close()
            self.log("Connection closed")

def main():
    parser = argparse.ArgumentParser(
        description="Check database schema and content on deployed board"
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
        "--db",
        help="Database path (auto-detected if not specified)"
    )
    parser.add_argument(
        "-v", "--verbose",
        action="store_true",
        help="Verbose output"
    )

    args = parser.parse_args()

    checker = DatabaseSchemaChecker(args.tty, args.baud, args.verbose)

    try:
        if not checker.connect():
            return 1

        # Find database
        db_path = args.db
        if not db_path:
            checker.log("Finding database location...")
            db_path = checker.find_database()
            if not db_path:
                checker.log("Database not found on board", "ERROR")
                checker.log("\nTry running: python3 scripts/deploy-to-board.py --tty /dev/ttyUSB0 --service --start", "INFO")
                return 1
            checker.log(f"Found database at: {db_path}")
        else:
            checker.log(f"Using database: {db_path}")

        # Check tables
        tables = checker.check_tables(db_path)

        # Show schema for key tables
        for table in ["sensors", "sensor_readings", "alarms"]:
            if table in tables:
                checker.check_table_schema(db_path, table)
                checker.check_sample_data(db_path, table, limit=3)

        # Show diagnostic
        checker.show_diagnostic(db_path, tables)

        # Show recommendations
        checker.show_recommendations(db_path, tables)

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
