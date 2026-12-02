#!/usr/bin/env python3
"""
View application logs via serial connection in real-time.
"""

import os
import sys
import time
import serial
import argparse
import signal

class SerialLogViewer:
    def __init__(self, tty, baud, verbose=False):
        self.tty = tty
        self.baud = baud
        self.verbose = verbose
        self.ser = None
        self.running = True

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

    def view_service_logs(self):
        """View systemd service logs."""
        self.log("Fetching service logs (last 50 lines)...")
        print("\n" + "="*60)
        self.send_cmd("journalctl -u monitoring-system.service -n 50", timeout=10.0)
        print("="*60 + "\n")

    def view_application_logs(self):
        """View application-specific logs."""
        self.log("Fetching application logs...")
        print("\n" + "="*60)
        self.send_cmd("cat /opt/monitoring-control/logs/application.log 2>/dev/null || echo 'No application log file'", timeout=5.0)
        print("="*60 + "\n")

    def stream_live_logs(self):
        """Stream logs in real-time (follow mode)."""
        self.log("Streaming live logs (press Ctrl+C to stop)...")
        print("="*60)
        print("LIVE SERVICE LOGS (follow mode)")
        print("="*60 + "\n")

        self.ser.reset_input_buffer()
        self.ser.write(b"journalctl -u monitoring-system.service -f\r")

        try:
            start = time.time()
            while self.running and (time.time() - start) < 3600:  # 1 hour timeout
                try:
                    chunk = self.ser.read(4096)
                    if chunk:
                        output = chunk.decode("utf-8", "replace").replace("\r", "")
                        print(output, end='', flush=True)
                except:
                    pass
        except KeyboardInterrupt:
            self.log("Stopped streaming logs")
            self.send_cmd("q", timeout=1.0, show_output=False)

    def view_filtered_logs(self, filter_term):
        """View logs filtered by term."""
        self.log(f"Fetching logs with filter: '{filter_term}'...")
        print("\n" + "="*60)
        self.send_cmd(f"journalctl -u monitoring-system.service | grep '{filter_term}'", timeout=10.0)
        print("="*60 + "\n")

    def view_logs_by_level(self, level="ERROR"):
        """View logs by level (ERROR, WARN, INFO, DEBUG)."""
        self.log(f"Fetching {level} level logs...")
        print("\n" + "="*60)
        self.send_cmd(f"journalctl -u monitoring-system.service | grep '{level}'", timeout=10.0)
        print("="*60 + "\n")

    def view_sensor_logs(self):
        """View sensor-specific logs."""
        self.log("Fetching sensor logs...")
        print("\n" + "="*60)
        self.send_cmd("journalctl -u monitoring-system.service | grep -E 'BH1750|sensor|i2c|lux'", timeout=10.0)
        print("="*60 + "\n")

    def view_system_status(self):
        """View service and system status."""
        self.log("Fetching system status...")
        print("\n" + "="*60)
        print("SERVICE STATUS:")
        print("="*60)
        self.send_cmd("systemctl status monitoring-system.service", timeout=5.0)
        print("\nRECENT EVENTS:")
        print("="*60)
        self.send_cmd("journalctl -u monitoring-system.service -n 20", timeout=5.0)
        print("="*60 + "\n")

    def save_logs_to_file(self, output_file):
        """Save all logs to a file."""
        self.log(f"Saving logs to {output_file}...")

        result = self.send_cmd("journalctl -u monitoring-system.service", timeout=15.0, show_output=False)

        try:
            with open(output_file, 'w') as f:
                f.write(result)
            self.log(f"Logs saved to {output_file}", "PASS")
            self.log(f"File size: {len(result)} bytes")
        except Exception as e:
            self.log(f"Failed to save logs: {e}", "ERROR")

    def cleanup(self):
        """Close serial connection."""
        if self.ser:
            try:
                self.ser.write(b"q")  # Quit any active command
            except:
                pass
            self.ser.close()
            self.log("Connection closed")

def signal_handler(sig, frame):
    print('\n\nInterrupted by user')
    sys.exit(0)

def main():
    signal.signal(signal.SIGINT, signal_handler)

    parser = argparse.ArgumentParser(
        description="View application logs via serial connection",
        formatter_class=argparse.RawDescriptionHelpFormatter,
        epilog="""
Examples:
  # View last 50 log lines
  python3 view-logs-serial.py

  # Stream logs in real-time
  python3 view-logs-serial.py --follow

  # View only errors
  python3 view-logs-serial.py --level ERROR

  # View sensor logs
  python3 view-logs-serial.py --sensor

  # View system status
  python3 view-logs-serial.py --status

  # Save logs to file
  python3 view-logs-serial.py --save logs.txt

  # Filter logs
  python3 view-logs-serial.py --filter "BH1750"

  # Verbose mode
  python3 view-logs-serial.py --follow --verbose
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
        "--follow", "-f",
        action="store_true",
        help="Stream logs in real-time (follow mode, like tail -f)"
    )
    parser.add_argument(
        "--level",
        choices=["ERROR", "WARN", "INFO", "DEBUG"],
        help="Filter logs by level"
    )
    parser.add_argument(
        "--filter",
        help="Filter logs by search term"
    )
    parser.add_argument(
        "--sensor",
        action="store_true",
        help="View sensor-specific logs"
    )
    parser.add_argument(
        "--status",
        action="store_true",
        help="View service status and recent logs"
    )
    parser.add_argument(
        "--save",
        help="Save all logs to file"
    )
    parser.add_argument(
        "-v", "--verbose",
        action="store_true",
        help="Verbose output"
    )

    args = parser.parse_args()

    viewer = SerialLogViewer(args.tty, args.baud, args.verbose)

    try:
        if not viewer.connect():
            return 1

        # Route to appropriate command
        if args.follow:
            viewer.stream_live_logs()
        elif args.level:
            viewer.view_logs_by_level(args.level)
        elif args.filter:
            viewer.view_filtered_logs(args.filter)
        elif args.sensor:
            viewer.view_sensor_logs()
        elif args.status:
            viewer.view_system_status()
        elif args.save:
            viewer.save_logs_to_file(args.save)
        else:
            # Default: show last 50 lines
            viewer.view_service_logs()

        return 0

    except Exception as e:
        viewer.log(f"Error: {e}", "ERROR")
        return 1
    finally:
        viewer.cleanup()

if __name__ == "__main__":
    sys.exit(main())
