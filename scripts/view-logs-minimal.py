#!/usr/bin/env python3
"""
View application logs on minimal systems (no systemd/journalctl).
Works with file-based logging and dmesg fallback.
"""

import os
import sys
import time
import serial
import argparse

class MinimalLogViewer:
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

    def view_app_logs(self):
        """View application logs from file."""
        print("\n" + "="*60)
        print("APPLICATION LOGS (file-based)")
        print("="*60 + "\n")

        # Try multiple possible log locations
        log_paths = [
            "/opt/monitoring-control/logs/application.log",
            "/tmp/monitoring.log",
            "/var/log/monitoring-system.log",
            "/opt/monitoring-control/monitoring.log",
        ]

        for log_path in log_paths:
            result = self.send_cmd(f"test -f {log_path} && echo 'FOUND' || echo 'NOT_FOUND'", timeout=3.0, show_output=False)
            if "FOUND" in result:
                print(f"[INFO] Log file found: {log_path}\n")
                self.send_cmd(f"tail -50 {log_path}", timeout=5.0)
                return True

        print("[WARN] No log files found in common locations")
        print("       Available log locations searched:")
        for path in log_paths:
            print(f"       - {path}")
        return False

    def view_process_output(self):
        """Try to view process output."""
        print("\n" + "="*60)
        print("PROCESS INFORMATION")
        print("="*60 + "\n")

        result = self.send_cmd("ps aux | grep monitoring-control-system | grep -v grep", timeout=3.0, show_output=False)

        if "monitoring-control-system" in result:
            print("[INFO] Process is running:")
            print(result)
            return True
        else:
            print("[WARN] Process not currently running")
            return False

    def view_kernel_logs(self):
        """View kernel logs via dmesg."""
        print("\n" + "="*60)
        print("KERNEL LOGS (last 30 lines)")
        print("="*60 + "\n")

        result = self.send_cmd("dmesg | tail -30 2>/dev/null || echo 'dmesg not available'", timeout=5.0, show_output=False)

        if "dmesg not available" not in result:
            print(result)
            return True
        else:
            print("[WARN] dmesg not available on this system")
            return False

    def capture_live_output(self, duration=60):
        """Capture live output from serial for specified duration."""
        print("\n" + "="*60)
        print(f"CAPTURING LIVE OUTPUT ({duration} seconds)")
        print("="*60 + "\n")

        print("[INFO] Capturing output from serial connection...\n")

        self.ser.reset_input_buffer()

        start = time.time()
        while time.time() - start < duration:
            try:
                chunk = self.ser.read(4096)
                if chunk:
                    output = chunk.decode("utf-8", "replace")
                    print(output, end='', flush=True)
            except:
                pass

        print(f"\n[INFO] Capture ended after {duration} seconds")

    def view_syslog(self):
        """Try to view syslog."""
        print("\n" + "="*60)
        print("SYSTEM LOG (syslog)")
        print("="*60 + "\n")

        # Try different syslog locations
        log_paths = [
            "/var/log/messages",
            "/var/log/syslog",
            "/var/log/kern.log",
        ]

        for log_path in log_paths:
            result = self.send_cmd(f"test -f {log_path} && tail -20 {log_path} || echo 'NOT_FOUND'", timeout=5.0, show_output=False)
            if "NOT_FOUND" not in result:
                print(f"[INFO] Log file: {log_path}\n")
                print(result)
                return True

        print("[WARN] No syslog files found")
        return False

    def cleanup(self):
        """Close serial connection."""
        if self.ser:
            self.ser.close()

def main():
    parser = argparse.ArgumentParser(
        description="View logs on minimal systems (no systemd)",
        formatter_class=argparse.RawDescriptionHelpFormatter,
        epilog="""
Examples:
  # View application logs
  python3 view-logs-minimal.py

  # Capture live output for 30 seconds
  python3 view-logs-minimal.py --capture 30

  # View kernel logs
  python3 view-logs-minimal.py --dmesg

  # View syslog
  python3 view-logs-minimal.py --syslog

  # View all available logs
  python3 view-logs-minimal.py --all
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
        "--capture",
        type=int,
        help="Capture live output for N seconds"
    )
    parser.add_argument(
        "--dmesg",
        action="store_true",
        help="View kernel logs"
    )
    parser.add_argument(
        "--syslog",
        action="store_true",
        help="View syslog"
    )
    parser.add_argument(
        "--process",
        action="store_true",
        help="View process info"
    )
    parser.add_argument(
        "--all",
        action="store_true",
        help="View all available logs"
    )

    args = parser.parse_args()

    viewer = MinimalLogViewer(args.tty, args.baud)

    try:
        if not viewer.connect():
            return 1

        if args.all:
            viewer.view_app_logs()
            viewer.view_process_output()
            viewer.view_syslog()
            viewer.view_kernel_logs()
        elif args.capture:
            viewer.capture_live_output(args.capture)
        elif args.dmesg:
            viewer.view_kernel_logs()
        elif args.syslog:
            viewer.view_syslog()
        elif args.process:
            viewer.view_process_output()
        else:
            # Default: show app logs and process info
            viewer.view_app_logs()
            viewer.view_process_output()

        return 0

    except Exception as e:
        print(f"[ERROR] Error: {e}")
        import traceback
        traceback.print_exc()
        return 1

    finally:
        viewer.cleanup()

if __name__ == "__main__":
    sys.exit(main())
