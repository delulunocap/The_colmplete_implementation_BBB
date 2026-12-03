#!/usr/bin/env python3
"""
Start monitoring-control application over serial connection
"""

import os
import sys
import serial
import time
import argparse

class ApplicationStarter:
    def __init__(self, tty, baud):
        self.tty = tty
        self.baud = baud
        self.ser = None

    def log(self, msg):
        print(f"[*] {msg}")

    def connect(self):
        try:
            self.log(f"Connecting to {self.tty} at {self.baud} baud...")
            self.ser = serial.Serial(self.tty, self.baud, timeout=0.5, write_timeout=10)
            time.sleep(0.5)
            self.log("✓ Connected")
            return True
        except Exception as e:
            print(f"[✗] Failed to connect: {e}")
            return False

    def send_cmd(self, cmd, timeout=5.0):
        """Send command and get response."""
        self.ser.reset_input_buffer()
        self.ser.write((cmd + "\r").encode())
        self.log(f"Sent: {cmd}")

        buf = b""
        start = time.time()
        while time.time() - start < timeout:
            chunk = self.ser.read(4096)
            if chunk:
                buf += chunk
                if b"# " in buf or b"$ " in buf:
                    time.sleep(0.1)
                    break

        result = buf.decode("utf-8", "replace").replace("\r", "")
        return result

    def start(self):
        """Start the application."""
        try:
            if not self.connect():
                return False

            self.log("")
            self.log("Starting application...")
            result = self.send_cmd("/opt/monitoring-control/start.sh &")

            self.log("✓ Startup command sent")
            self.log("")
            self.log("Waiting for application to initialize (5 seconds)...")
            time.sleep(5)

            self.log("")
            self.log("Checking if application is running...")
            result = self.send_cmd("ps aux | grep -E '[m]onitoring-control-system'")

            if "monitoring-control-system" in result:
                self.log("✓ Application is RUNNING!")
            else:
                self.log("⚠ Application may still be starting...")

            self.log("")
            self.log("Checking if port 8080 is listening...")
            result = self.send_cmd("netstat -tln | grep 8080")

            if "8080" in result:
                self.log("✓ Port 8080 is LISTENING!")
                self.log("")
                self.log("SUCCESS: Application started and ready!")
                self.log("")
                self.log("Next: Run database reader to see data")
                self.log("  python3 scripts/read-database.py")
                return True
            else:
                self.log("⚠ Port 8080 not listening yet...")
                self.log("Application may still be initializing...")
                return True

        except Exception as e:
            print(f"[✗] Error: {e}")
            return False
        finally:
            if self.ser:
                self.ser.close()

def main():
    parser = argparse.ArgumentParser(
        description="Start monitoring-control application over serial"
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

    args = parser.parse_args()

    starter = ApplicationStarter(args.tty, args.baud)
    success = starter.start()

    sys.exit(0 if success else 1)

if __name__ == "__main__":
    main()
