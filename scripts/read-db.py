#!/usr/bin/env python3
"""
Read and display database values from the monitoring control system.
Supports both local SQLite and remote API access.
"""

import os
import sys
import sqlite3
import argparse
import json
from datetime import datetime
from pathlib import Path

class DatabaseReader:
    def __init__(self, db_path=None, verbose=False):
        self.db_path = db_path or "/opt/monitoring-control/data/monitoring.db"
        self.verbose = verbose
        self.conn = None

    def connect(self):
        """Connect to SQLite database."""
        try:
            if not os.path.exists(self.db_path):
                print(f"[ERROR] Database not found: {self.db_path}")
                return False

            self.conn = sqlite3.connect(self.db_path)
            self.conn.row_factory = sqlite3.Row
            print(f"[INFO] Connected to database: {self.db_path}")
            return True
        except Exception as e:
            print(f"[ERROR] Failed to connect: {e}")
            return False

    def close(self):
        """Close database connection."""
        if self.conn:
            self.conn.close()

    def execute_query(self, query):
        """Execute query and return results."""
        try:
            cursor = self.conn.cursor()
            cursor.execute(query)
            return cursor.fetchall()
        except Exception as e:
            print(f"[ERROR] Query failed: {e}")
            return []

    def show_tables(self):
        """Show all tables in database."""
        print("\n" + "="*60)
        print("DATABASE TABLES")
        print("="*60 + "\n")

        query = "SELECT name FROM sqlite_master WHERE type='table';"
        tables = self.execute_query(query)

        if not tables:
            print("No tables found")
            return

        for table in tables:
            print(f"  • {table[0]}")

    def show_table_schema(self, table_name):
        """Show schema of a table."""
        print(f"\n{'='*60}")
        print(f"TABLE: {table_name}")
        print("="*60 + "\n")

        query = f"PRAGMA table_info({table_name});"
        columns = self.execute_query(query)

        print("Columns:")
        for col in columns:
            col_id, name, type_, notnull, default, pk = col
            print(f"  {name:20} {type_:15} {'NOT NULL' if notnull else ''}")

    def show_sensors(self):
        """Display all sensors."""
        print("\n" + "="*60)
        print("SENSORS")
        print("="*60 + "\n")

        query = "SELECT id, name, sensor_type, address, is_active FROM sensors ORDER BY id;"
        rows = self.execute_query(query)

        if not rows:
            print("No sensors found")
            return

        print(f"{'ID':<5} {'Name':<20} {'Type':<15} {'Address':<10} {'Active':<10}")
        print("-" * 60)

        for row in rows:
            sensor_id, name, sensor_type, address, is_active = row
            active = "✓ Yes" if is_active else "✗ No"
            print(f"{sensor_id:<5} {name:<20} {sensor_type:<15} {address:<10} {active:<10}")

    def show_readings(self, limit=50, sensor_id=None):
        """Display recent sensor readings."""
        print("\n" + "="*60)
        print(f"SENSOR READINGS (last {limit})")
        print("="*60 + "\n")

        if sensor_id:
            query = f"""
                SELECT id, sensor_id, value, unit, timestamp
                FROM sensor_readings
                WHERE sensor_id = {sensor_id}
                ORDER BY timestamp DESC
                LIMIT {limit};
            """
        else:
            query = f"""
                SELECT id, sensor_id, value, unit, timestamp
                FROM sensor_readings
                ORDER BY timestamp DESC
                LIMIT {limit};
            """

        rows = self.execute_query(query)

        if not rows:
            print("No readings found")
            return

        print(f"{'ID':<8} {'Sensor':<8} {'Value':<15} {'Unit':<8} {'Timestamp':<19}")
        print("-" * 60)

        for row in rows:
            reading_id, sensor_id, value, unit, timestamp = row
            print(f"{reading_id:<8} {sensor_id:<8} {value:<15.2f} {unit:<8} {timestamp:<19}")

    def show_alarms(self, limit=50):
        """Display recent alarms."""
        print("\n" + "="*60)
        print(f"ALARMS (last {limit})")
        print("="*60 + "\n")

        query = f"""
            SELECT id, sensor_id, severity, message, is_active, timestamp
            FROM alarms
            ORDER BY timestamp DESC
            LIMIT {limit};
        """

        rows = self.execute_query(query)

        if not rows:
            print("No alarms found")
            return

        print(f"{'ID':<5} {'Sensor':<8} {'Severity':<10} {'Message':<30} {'Active':<8} {'Timestamp':<19}")
        print("-" * 90)

        for row in rows:
            alarm_id, sensor_id, severity, message, is_active, timestamp = row
            active = "✓" if is_active else "✗"
            # Truncate message if too long
            msg = message[:28] + ".." if len(message) > 30 else message
            print(f"{alarm_id:<5} {sensor_id:<8} {severity:<10} {msg:<30} {active:<8} {timestamp:<19}")

    def show_events(self, limit=50):
        """Display recent events."""
        print("\n" + "="*60)
        print(f"EVENTS (last {limit})")
        print("="*60 + "\n")

        query = f"""
            SELECT id, event_type, description, timestamp
            FROM events
            ORDER BY timestamp DESC
            LIMIT {limit};
        """

        rows = self.execute_query(query)

        if not rows:
            print("No events found")
            return

        print(f"{'ID':<8} {'Type':<20} {'Description':<35} {'Timestamp':<19}")
        print("-" * 85)

        for row in rows:
            event_id, event_type, description, timestamp = row
            # Truncate description if too long
            desc = description[:33] + ".." if len(description) > 35 else description
            print(f"{event_id:<8} {event_type:<20} {desc:<35} {timestamp:<19}")

    def show_rules(self):
        """Display all rules."""
        print("\n" + "="*60)
        print("RULES")
        print("="*60 + "\n")

        query = "SELECT id, name, sensor_id, condition, action, is_enabled FROM rules ORDER BY id;"
        rows = self.execute_query(query)

        if not rows:
            print("No rules found")
            return

        print(f"{'ID':<5} {'Name':<20} {'Sensor':<8} {'Condition':<15} {'Action':<20} {'Enabled':<10}")
        print("-" * 90)

        for row in rows:
            rule_id, name, sensor_id, condition, action, is_enabled = row
            enabled = "✓ Yes" if is_enabled else "✗ No"
            print(f"{rule_id:<5} {name:<20} {sensor_id:<8} {condition:<15} {action:<20} {enabled:<10}")

    def show_summary(self):
        """Show database summary."""
        print("\n" + "="*60)
        print("DATABASE SUMMARY")
        print("="*60 + "\n")

        # Count sensors
        result = self.execute_query("SELECT COUNT(*) FROM sensors;")
        sensor_count = result[0][0] if result else 0
        print(f"Total Sensors:        {sensor_count}")

        # Count readings
        result = self.execute_query("SELECT COUNT(*) FROM sensor_readings;")
        reading_count = result[0][0] if result else 0
        print(f"Total Readings:       {reading_count}")

        # Count active alarms
        result = self.execute_query("SELECT COUNT(*) FROM alarms WHERE is_active = 1;")
        active_alarms = result[0][0] if result else 0
        print(f"Active Alarms:        {active_alarms}")

        # Count events
        result = self.execute_query("SELECT COUNT(*) FROM events;")
        event_count = result[0][0] if result else 0
        print(f"Total Events:         {event_count}")

        # Count rules
        result = self.execute_query("SELECT COUNT(*) FROM rules;")
        rule_count = result[0][0] if result else 0
        print(f"Total Rules:          {rule_count}")

        # Latest reading
        result = self.execute_query("""
            SELECT value, unit, timestamp
            FROM sensor_readings
            ORDER BY timestamp DESC
            LIMIT 1;
        """)
        if result:
            value, unit, timestamp = result[0]
            print(f"\nLatest Reading:       {value:.2f} {unit} at {timestamp}")

    def export_to_json(self, output_file):
        """Export database to JSON."""
        print(f"\n[INFO] Exporting database to {output_file}...")

        data = {}

        # Export sensors
        query = "SELECT * FROM sensors;"
        rows = self.execute_query(query)
        data['sensors'] = [dict(row) for row in rows]

        # Export latest readings
        query = "SELECT * FROM sensor_readings ORDER BY timestamp DESC LIMIT 100;"
        rows = self.execute_query(query)
        data['readings'] = [dict(row) for row in rows]

        # Export alarms
        query = "SELECT * FROM alarms ORDER BY timestamp DESC LIMIT 100;"
        rows = self.execute_query(query)
        data['alarms'] = [dict(row) for row in rows]

        # Export events
        query = "SELECT * FROM events ORDER BY timestamp DESC LIMIT 100;"
        rows = self.execute_query(query)
        data['events'] = [dict(row) for row in rows]

        # Export rules
        query = "SELECT * FROM rules;"
        rows = self.execute_query(query)
        data['rules'] = [dict(row) for row in rows]

        try:
            with open(output_file, 'w') as f:
                json.dump(data, f, indent=2, default=str)
            print(f"[INFO] Exported to {output_file}")
            return True
        except Exception as e:
            print(f"[ERROR] Export failed: {e}")
            return False

def main():
    parser = argparse.ArgumentParser(
        description="Read database values from monitoring system",
        formatter_class=argparse.RawDescriptionHelpFormatter,
        epilog="""
Examples:
  python3 read-db.py --summary           # Show database summary
  python3 read-db.py --sensors           # Show all sensors
  python3 read-db.py --readings          # Show last 50 readings
  python3 read-db.py --readings 100      # Show last 100 readings
  python3 read-db.py --alarms            # Show recent alarms
  python3 read-db.py --events            # Show recent events
  python3 read-db.py --rules             # Show all rules
  python3 read-db.py --tables            # Show all tables
  python3 read-db.py --schema sensors    # Show sensors table schema
  python3 read-db.py --all               # Show everything
  python3 read-db.py --export data.json  # Export to JSON file
        """
    )

    parser.add_argument(
        "--db",
        default="/opt/monitoring-control/data/monitoring.db",
        help="Path to database file"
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
        "--sensor-id",
        type=int,
        help="Filter readings by sensor ID"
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
        "--tables",
        action="store_true",
        help="Show all tables"
    )
    parser.add_argument(
        "--schema",
        help="Show schema for a table"
    )
    parser.add_argument(
        "--export",
        help="Export database to JSON file"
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

    reader = DatabaseReader(args.db, args.verbose)

    try:
        if not reader.connect():
            return 1

        # Handle export
        if args.export:
            reader.export_to_json(args.export)
            return 0

        # Handle schema
        if args.schema:
            reader.show_table_schema(args.schema)
            return 0

        # Handle tables
        if args.tables:
            reader.show_tables()
            return 0

        # Handle individual options
        if args.summary or args.all:
            reader.show_summary()

        if args.sensors or args.all:
            reader.show_sensors()

        if args.readings is not None or args.all:
            limit = args.readings if args.readings is not None else 50
            reader.show_readings(limit=limit, sensor_id=args.sensor_id)

        if args.alarms or args.all:
            reader.show_alarms()

        if args.events or args.all:
            reader.show_events()

        if args.rules or args.all:
            reader.show_rules()

        # If no options specified, show summary
        if not any([args.summary, args.sensors, args.readings is not None,
                   args.alarms, args.events, args.rules, args.tables,
                   args.schema, args.export, args.all]):
            reader.show_summary()

        return 0

    except Exception as e:
        print(f"[ERROR] {e}")
        import traceback
        traceback.print_exc()
        return 1

    finally:
        reader.close()

if __name__ == "__main__":
    sys.exit(main())
