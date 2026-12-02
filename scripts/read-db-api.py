#!/usr/bin/env python3
"""
Read database values via REST API (simpler alternative to direct DB access).
Works remotely without needing database file access.
"""

import sys
import argparse
import requests
import json
from datetime import datetime

class APIReader:
    def __init__(self, base_url, verbose=False):
        self.base_url = base_url.rstrip('/')
        self.verbose = verbose

    def get(self, endpoint):
        """Make GET request to API."""
        try:
            url = f"{self.base_url}{endpoint}"
            if self.verbose:
                print(f"[DEBUG] GET {url}")

            response = requests.get(url, timeout=5)
            response.raise_for_status()

            return response.json()
        except requests.exceptions.ConnectionError:
            print(f"[ERROR] Cannot connect to {self.base_url}")
            return None
        except Exception as e:
            print(f"[ERROR] Request failed: {e}")
            return None

    def show_summary(self):
        """Show database summary from API."""
        print("\n" + "="*60)
        print("SYSTEM SUMMARY")
        print("="*60 + "\n")

        # Get diagnostics
        data = self.get("/api/diagnostics")
        if data and 'data' in data:
            diag = data['data']
            print(f"Status:               {diag.get('status', 'Unknown')}")
            print(f"Uptime:               {diag.get('uptime', 'N/A')}")
            print(f"CPU Usage:            {diag.get('cpu_usage', 'N/A')}%")
            print(f"Memory Usage:         {diag.get('memory_usage', 'N/A')}%")
            print(f"Active Sensors:       {diag.get('sensor_count', 0)}")
            print(f"Active Alarms:        {diag.get('alarm_count', 0)}")

    def show_sensors(self):
        """Show all sensors."""
        print("\n" + "="*60)
        print("SENSORS")
        print("="*60 + "\n")

        data = self.get("/api/sensors")
        if not data or 'data' not in data:
            print("Failed to fetch sensors")
            return

        sensors = data['data']
        if not sensors:
            print("No sensors found")
            return

        print(f"{'ID':<5} {'Name':<20} {'Type':<15} {'Status':<10}")
        print("-" * 50)

        for sensor in sensors:
            sensor_id = sensor.get('id', '')
            name = sensor.get('name', '')
            sensor_type = sensor.get('type', '')
            status = sensor.get('status', '')
            print(f"{sensor_id:<5} {name:<20} {sensor_type:<15} {status:<10}")

    def show_readings(self, limit=50):
        """Show recent readings."""
        print("\n" + "="*60)
        print(f"READINGS (last {limit})")
        print("="*60 + "\n")

        data = self.get(f"/api/readings?limit={limit}")
        if not data or 'data' not in data:
            print("Failed to fetch readings")
            return

        readings = data['data']
        if not readings:
            print("No readings found")
            return

        print(f"{'Sensor':<20} {'Value':<15} {'Unit':<8} {'Timestamp':<19}")
        print("-" * 65)

        for reading in readings:
            sensor_name = reading.get('sensor_name', 'Unknown')
            value = reading.get('value', 0)
            unit = reading.get('unit', '')
            timestamp = reading.get('timestamp', '')

            # Format timestamp
            if timestamp:
                try:
                    dt = datetime.fromisoformat(timestamp.replace('Z', '+00:00'))
                    timestamp = dt.strftime('%Y-%m-%d %H:%M:%S')
                except:
                    pass

            print(f"{sensor_name:<20} {value:<15.2f} {unit:<8} {timestamp:<19}")

    def show_alarms(self, limit=50):
        """Show recent alarms."""
        print("\n" + "="*60)
        print(f"ALARMS (last {limit})")
        print("="*60 + "\n")

        data = self.get(f"/api/alarms?limit={limit}")
        if not data or 'data' not in data:
            print("Failed to fetch alarms")
            return

        alarms = data['data']
        if not alarms:
            print("No alarms found")
            return

        print(f"{'Sensor':<20} {'Severity':<10} {'Message':<30} {'Status':<10}")
        print("-" * 75)

        for alarm in alarms:
            sensor_name = alarm.get('sensor_name', 'Unknown')
            severity = alarm.get('severity', '')
            message = alarm.get('message', '')
            status = alarm.get('status', '')

            # Truncate message
            msg = message[:28] + ".." if len(message) > 30 else message

            print(f"{sensor_name:<20} {severity:<10} {msg:<30} {status:<10}")

    def show_latest_reading(self):
        """Show latest reading from each sensor."""
        print("\n" + "="*60)
        print("LATEST READINGS")
        print("="*60 + "\n")

        data = self.get("/api/readings?limit=1")
        if not data or 'data' not in data:
            print("Failed to fetch readings")
            return

        readings = data['data']
        if not readings:
            print("No readings found")
            return

        for reading in readings:
            sensor_name = reading.get('sensor_name', 'Unknown')
            value = reading.get('value', 0)
            unit = reading.get('unit', '')
            timestamp = reading.get('timestamp', '')

            print(f"{sensor_name}: {value:.2f} {unit}")
            if timestamp:
                try:
                    dt = datetime.fromisoformat(timestamp.replace('Z', '+00:00'))
                    print(f"  Last updated: {dt.strftime('%Y-%m-%d %H:%M:%S')}")
                except:
                    print(f"  Last updated: {timestamp}")

    def export_to_json(self, output_file):
        """Export data to JSON file."""
        print(f"\n[INFO] Exporting to {output_file}...")

        data = {
            'sensors': self.get("/api/sensors"),
            'readings': self.get("/api/readings?limit=100"),
            'alarms': self.get("/api/alarms?limit=100"),
            'diagnostics': self.get("/api/diagnostics"),
        }

        try:
            with open(output_file, 'w') as f:
                json.dump(data, f, indent=2)
            print(f"[INFO] Exported to {output_file}")
            return True
        except Exception as e:
            print(f"[ERROR] Export failed: {e}")
            return False

def main():
    parser = argparse.ArgumentParser(
        description="Read database values via REST API",
        formatter_class=argparse.RawDescriptionHelpFormatter,
        epilog="""
Examples:
  python3 read-db-api.py                              # Show summary
  python3 read-db-api.py --url http://192.168.1.100:5000
  python3 read-db-api.py --sensors                    # Show all sensors
  python3 read-db-api.py --readings                   # Show last 50 readings
  python3 read-db-api.py --readings 100               # Show last 100 readings
  python3 read-db-api.py --alarms                     # Show recent alarms
  python3 read-db-api.py --latest                     # Show latest reading
  python3 read-db-api.py --all                        # Show everything
  python3 read-db-api.py --export data.json           # Export to JSON
  python3 read-db-api.py -v --sensors                 # Verbose output
        """
    )

    parser.add_argument(
        "--url",
        default="http://localhost:5000",
        help="Base URL of monitoring system (default: http://localhost:5000)"
    )
    parser.add_argument(
        "--summary",
        action="store_true",
        help="Show system summary"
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
        "--latest",
        action="store_true",
        help="Show latest reading from each sensor"
    )
    parser.add_argument(
        "--export",
        help="Export to JSON file"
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

    reader = APIReader(args.url, args.verbose)

    try:
        # Handle export
        if args.export:
            reader.export_to_json(args.export)
            return 0

        # Handle individual options
        if args.summary or args.all:
            reader.show_summary()

        if args.sensors or args.all:
            reader.show_sensors()

        if args.readings is not None or args.all:
            limit = args.readings if args.readings is not None else 50
            reader.show_readings(limit=limit)

        if args.alarms or args.all:
            reader.show_alarms()

        if args.latest:
            reader.show_latest_reading()

        # If no options specified, show summary
        if not any([args.summary, args.sensors, args.readings is not None,
                   args.alarms, args.latest, args.export, args.all]):
            reader.show_summary()

        return 0

    except Exception as e:
        print(f"[ERROR] {e}")
        import traceback
        traceback.print_exc()
        return 1

if __name__ == "__main__":
    sys.exit(main())
