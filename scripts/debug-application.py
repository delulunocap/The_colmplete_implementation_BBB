#!/usr/bin/env python3
"""
Debug application issues - run in foreground to see errors
"""

import os
import sys
import serial
import time
import argparse

class ApplicationDebugger:
    def __init__(self, tty, baud):
        self.tty = tty
        self.baud = baud
        self.ser = None

    def log(self, msg, level="INFO"):
        if level == "INFO":
            print(f"[i] {msg}")
        elif level == "PASS":
            print(f"[✓] {msg}")
        elif level == "WARN":
            print(f"[!] {msg}")
        elif level == "ERROR":
            print(f"[✗] {msg}")
        elif level == "DATA":
            print(msg)

    def connect(self):
        try:
            self.log(f"Connecting to {self.tty}...")
            self.ser = serial.Serial(self.tty, self.baud, timeout=0.5, write_timeout=10)
            time.sleep(0.5)
            self.log("Connected", "PASS")
            return True
        except Exception as e:
            self.log(f"Failed to connect: {e}", "ERROR")
            return False

    def send_cmd(self, cmd, timeout=5.0):
        """Send command and get response."""
        self.ser.reset_input_buffer()
        self.ser.write((cmd + "\r").encode())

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

    def debug(self):
        """Debug application issues."""
        try:
            if not self.connect():
                return False

            print("\n" + "="*70)
            print("Application Debugger")
            print("="*70 + "\n")

            # Step 1: Kill any existing process
            self.log("Step 1: Killing any existing processes...")
            result = self.send_cmd("killall -9 monitoring-control-system 2>/dev/null; sleep 1; echo KILLED")
            self.log("Processes cleared", "PASS")

            # Step 2: Check what's on port 8080
            self.log("\nStep 2: Checking what's listening on port 8080...")
            result = self.send_cmd("lsof -i :8080 2>/dev/null || netstat -tlnp 2>/dev/null | grep 8080 || echo 'Nothing found'")
            print(result)

            # Step 3: Check binary integrity
            self.log("\nStep 3: Checking binary...")
            result = self.send_cmd("file /opt/monitoring-control/bin/monitoring-control-system")
            print(result)

            # Step 4: Check if binary is executable
            self.log("\nStep 4: Checking permissions...")
            result = self.send_cmd("ls -la /opt/monitoring-control/bin/monitoring-control-system")
            print(result)

            # Step 5: Try to run binary in foreground with timeout
            self.log("\nStep 5: Running application in foreground (10 second timeout)...")
            self.log("This will show any startup errors:")
            print("-" * 70)

            self.ser.reset_input_buffer()
            # Send command without waiting for it to complete
            self.ser.write(b"timeout 10 /opt/monitoring-control/bin/monitoring-control-system\r")

            # Collect output for 15 seconds
            output = b""
            start = time.time()
            while time.time() - start < 15:
                chunk = self.ser.read(4096)
                if chunk:
                    output += chunk
                    # Print in real-time
                    text = chunk.decode("utf-8", "replace")
                    print(text, end="", flush=True)
                time.sleep(0.1)

            print("-" * 70)

            # Step 6: Check if database was created
            self.log("\nStep 6: Checking if database was created...")
            result = self.send_cmd("ls -la /opt/monitoring-control/data/")
            print(result)

            # Step 7: Check config file
            self.log("\nStep 7: Checking config file...")
            result = self.send_cmd("cat /etc/monitoring-control/config.yaml")
            print(result)

            return True

        except Exception as e:
            self.log(f"Error: {e}", "ERROR")
            return False
        finally:
            if self.ser:
                self.ser.close()

def main():
    parser = argparse.ArgumentParser(
        description="Debug application issues"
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

    args = parser.parse_args()

    debugger = ApplicationDebugger(args.tty, args.baud)
    success = debugger.debug()

    sys.exit(0 if success else 1)

if __name__ == "__main__":
    main()
