#!/usr/bin/env python3
"""
View application logs via serial - FIXED for minimal systems.
Handles PATH issues by using absolute paths and fallback methods.
"""

import os
import sys
import time
import serial
import argparse

class SerialLogViewerFixed:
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

    def send_cmd(self, cmd, timeout=None, check_prompt=True, show_output=True):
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
                    if check_prompt and (b"# " in buf or b"$ " in buf or b"# \r" in buf):
                        time.sleep(0.1)
                        break
            except:
                pass

        result = buf.decode("utf-8", "replace").replace("\r", "")

        if show_output:
            print(result, end='', flush=True)

        if self.verbose:
            self.log(f"CMD: {cmd}", "DEBUG")

        return result

    def try_journalctl(self, filter_expr=""):
        """Try journalctl with absolute path."""
        # Try absolute paths
        for journalctl_path in ["/usr/bin/journalctl", "/bin/journalctl", "journalctl"]:
            # First check if it exists
            check_cmd = f"test -f {journalctl_path} && echo FOUND || echo NOT_FOUND"
            result = self.send_cmd(check_cmd, timeout=3.0, show_output=False)

            if "FOUND" in result:
                # Build the actual command
                if filter_expr:
                    cmd = f"{journalctl_path} -u monitoring-system.service | grep -E '{filter_expr}'"
                else:
                    cmd = f"{journalctl_path} -u monitoring-system.service -n 50"

                print("\n" + "="*60)
                print("SERVICE LOGS (via journalctl)")
                print("="*60 + "\n")

                self.send_cmd(cmd, timeout=10.0)
                return True

        return False

    def fallback_to_kernel_logs(self):
        """Fallback to kernel logs if journalctl fails."""
        print("\n" + "="*60)
        print("KERNEL LOGS (dmesg - last 30 lines)")
        print("="*60 + "\n")

        self.send_cmd("dmesg | tail -30 2>/dev/null || echo 'dmesg not available'", timeout=5.0)

    def view_sensor_logs(self):
        """View sensor logs - try journalctl first, then fallback."""
        self.log("Fetching sensor logs...")

        if not self.try_journalctl("BH1750|sensor|i2c|lux"):
            self.log("journalctl not in PATH, using kernel logs...", "WARN")
            self.fallback_to_kernel_logs()

    def view_process_info(self):
        """View running process info."""
        print("\n" + "="*60)
        print("RUNNING PROCESSES")
        print("="*60 + "\n")

        self.send_cmd("ps aux | grep -E 'monitoring|httpd' | grep -v grep", timeout=5.0)

    def view_all_logs(self):
        """View all available logs."""
        self.view_process_info()
        self.view_sensor_logs()

    def view_kernel_logs(self):
        """View kernel logs via dmesg."""
        print("\n" + "="*60)
        print("KERNEL LOGS (dmesg - last 50 lines)")
        print("="*60 + "\n")

        self.send_cmd("dmesg | tail -50", timeout=5.0)

    def stream_logs(self):
        """Stream logs in real-time."""
        self.log("Streaming logs (press Ctrl+C to stop)...")
        print("\n" + "="*60)
        print("LIVE SERVICE LOGS")
        print("="*60 + "\n")

        # Try absolute path first
        for journalctl_path in ["/usr/bin/journalctl", "/bin/journalctl", "journalctl"]:
            check_cmd = f"test -f {journalctl_path} && echo FOUND || echo NOT_FOUND"
            result = self.send_cmd(check_cmd, timeout=3.0, show_output=False)

            if "FOUND" in result:
                cmd = f"{journalctl_path} -u monitoring-system.service -f"
                self.ser.reset_input_buffer()
                self.ser.write((cmd + "\r").encode())

                try:
                    start = time.time()
                    while self.running and (time.time() - start) < 3600:
                        try:
                            chunk = self.ser.read(4096)
                            if chunk:
                                output = chunk.decode("utf-8", "replace")
                                print(output, end='', flush=True)
                        except:
                            pass
                except KeyboardInterrupt:
                    self.log("Stopped streaming")
                    self.send_cmd("q", timeout=1.0, show_output=False)

                return True

        # Fallback
        self.log("journalctl not available, showing kernel logs instead...", "WARN")
        self.view_kernel_logs()

    def cleanup(self):
        """Close serial connection."""
        if self.ser:
            self.ser.close()
            self.log("Connection closed")

def main():
    parser = argparse.ArgumentParser(
        description="View application logs via serial (fixed for minimal systems)",
        formatter_class=argparse.RawDescriptionHelpFormatter,
        epilog="""
Examples:
  python3 view-logs-serial-fixed.py --tty /dev/ttyUSB0
  python3 view-logs-serial-fixed.py --tty /dev/ttyUSB0 --follow
  python3 view-logs-serial-fixed.py --tty /dev/ttyUSB0 --sensor
  python3 view-logs-serial-fixed.py --tty /dev/ttyUSB0 --kernel
  python3 view-logs-serial-fixed.py --tty /dev/ttyUSB0 --all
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
        "--follow", "-f",
        action="store_true",
        help="Stream logs in real-time"
    )
    parser.add_argument(
        "--sensor",
        action="store_true",
        help="View sensor-specific logs"
    )
    parser.add_argument(
        "--kernel",
        action="store_true",
        help="View kernel logs (dmesg)"
    )
    parser.add_argument(
        "--process",
        action="store_true",
        help="View running processes"
    )
    parser.add_argument(
        "--all",
        action="store_true",
        help="View all available logs"
    )
    parser.add_argument(
        "-v", "--verbose",
        action="store_true",
        help="Verbose output"
    )

    args = parser.parse_args()

    viewer = SerialLogViewerFixed(args.tty, args.baud, args.verbose)

    try:
        if not viewer.connect():
            return 1

        if args.follow:
            viewer.stream_logs()
        elif args.sensor:
            viewer.view_sensor_logs()
        elif args.kernel:
            viewer.view_kernel_logs()
        elif args.process:
            viewer.view_process_info()
        elif args.all:
            viewer.view_all_logs()
        else:
            # Default: show sensor logs (with fallback)
            viewer.view_sensor_logs()

        return 0

    except Exception as e:
        viewer.log(f"Error: {e}", "ERROR")
        return 1
    finally:
        viewer.cleanup()

if __name__ == "__main__":
    sys.exit(main())
