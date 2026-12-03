#!/usr/bin/env python3
"""
Deploy monitoring-control system to minimal BeagleBone (without tar/gzip)

For systems that don't have tar, gzip, or other tools installed.
Sends binary and config files directly via base64 encoding.

Usage:
  python3 deploy-minimal.py
  python3 deploy-minimal.py --tty /dev/ttyUSB1 --test
"""

import os
import sys
import base64
import time
import serial
import argparse

class MinimalDeployer:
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
            self.ser = serial.Serial(self.tty, self.baud, timeout=0.5, write_timeout=10)
            time.sleep(0.5)
            self.log("Connected")
            return True
        except Exception as e:
            self.log(f"Failed to connect: {e}", "ERROR")
            return False

    def send_cmd(self, cmd, timeout=10.0, check_prompt=True):
        """Send command and wait for response."""
        if not self.ser:
            raise RuntimeError("Not connected")

        self.ser.reset_input_buffer()
        self.ser.write((cmd + "\r").encode())

        buf = b""
        start = time.time()
        while time.time() - start < timeout:
            chunk = self.ser.read(4096)
            if chunk:
                buf += chunk
                if check_prompt and (b"# " in buf or b"$ " in buf or b"# \r" in buf):
                    time.sleep(0.05)
                    break

        result = buf.decode("utf-8", "replace").replace("\r", "")
        return result

    def send_binary_file(self, local_path, remote_path):
        """Send binary file via base64 encoding."""
        if not os.path.exists(local_path):
            self.log(f"File not found: {local_path}", "ERROR")
            return False

        with open(local_path, "rb") as f:
            file_data = f.read()

        b64_data = base64.b64encode(file_data).decode("ascii")
        total = len(b64_data)
        file_size = len(file_data)

        self.log(f"Transferring {os.path.basename(local_path)} ({file_size} bytes)...")

        # Create directory if needed
        remote_dir = os.path.dirname(remote_path)
        self.log(f"Creating directory: {remote_dir}")
        self.send_cmd(f"mkdir -p {remote_dir}")

        # Create the base64 file on board, then decode it
        self.log("Sending binary via base64...")
        self.ser.reset_input_buffer()
        self.ser.write(f"cat << 'BINARY_EOF' > /tmp/binary.b64\n".encode())
        time.sleep(0.2)

        chunk_size = 512
        for i in range(0, total, chunk_size):
            chunk = b64_data[i:i+chunk_size]
            self.ser.write((chunk + "\n").encode())

            if i % (chunk_size * 64) == 0:
                progress = int(i * 100 / total) if total > 0 else 0
                self.log(f"Transfer progress: {progress}%")
            time.sleep(0.01)

        self.ser.write(b"BINARY_EOF\n")
        time.sleep(1.0)
        result = self.send_cmd("echo DONE", timeout=5.0)

        if "DONE" not in result:
            self.log("Warning: Transfer may have been incomplete", "WARN")

        # Decode the base64 file
        self.log("Decoding binary on board...")
        cmd = f"cat /tmp/binary.b64 | base64 -d > {remote_path}"
        result = self.send_cmd(cmd, timeout=10.0)

        # Verify
        self.log("Verifying file...")
        result = self.send_cmd(f"ls -lh {remote_path}")
        self.log(f"File info: {result.strip()}")

        # Set executable
        self.log(f"Setting executable permission...")
        self.send_cmd(f"chmod +x {remote_path}")

        # Clean up temp file
        self.send_cmd("rm /tmp/binary.b64")

        return True

    def setup_directories(self):
        """Create necessary directories."""
        self.log("Setting up directories...")
        dirs = [
            "/opt/monitoring-control/bin",
            "/opt/monitoring-control/config",
            "/opt/monitoring-control/data",
            "/etc/monitoring-control"
        ]
        for d in dirs:
            self.send_cmd(f"mkdir -p {d}")
            self.log(f"Created: {d}")

    def create_config_file(self):
        """Create minimal configuration file."""
        self.log("Creating configuration file...")

        config_content = """# Monitoring Control System Configuration
server:
  port: 8080
  host: "0.0.0.0"

database:
  path: "/opt/monitoring-control/data/monitoring.db"

logging:
  level: "info"

application:
  thread_pool_size: 1
  max_sensors: 100
"""

        # Send config via heredoc
        self.ser.reset_input_buffer()
        self.ser.write(b"cat > /etc/monitoring-control/config.yaml << 'CONFIG_EOF'\n")
        time.sleep(0.2)

        for line in config_content.split('\n'):
            self.ser.write((line + "\n").encode())
            time.sleep(0.01)

        self.ser.write(b"CONFIG_EOF\n")
        time.sleep(0.5)
        self.send_cmd("echo CONFIG_DONE")

        self.log("Configuration file created")

    def create_startup_script(self):
        """Create startup script for minimal systems."""
        self.log("Creating startup script...")

        startup_script = """#!/bin/sh
# Startup script for monitoring-control

cd /opt/monitoring-control
exec ./bin/monitoring-control-system
"""

        self.ser.reset_input_buffer()
        self.ser.write(b"cat > /opt/monitoring-control/start.sh << 'SCRIPT_EOF'\n")
        time.sleep(0.2)

        for line in startup_script.split('\n'):
            self.ser.write((line + "\n").encode())
            time.sleep(0.01)

        self.ser.write(b"SCRIPT_EOF\n")
        time.sleep(0.5)
        self.send_cmd("echo SCRIPT_DONE")

        # Make executable
        self.send_cmd("chmod +x /opt/monitoring-control/start.sh")
        self.log("Startup script created: /opt/monitoring-control/start.sh")

    def test_binary(self):
        """Test if binary runs."""
        self.log("Testing binary execution...")

        # Try to run with timeout
        result = self.send_cmd("timeout 2 /opt/monitoring-control/bin/monitoring-control-system 2>&1 | head -20", timeout=5.0)

        if result.strip():
            self.log("Binary execution test:")
            print(result[:200])
            return True
        else:
            self.log("Binary produced no output", "WARN")
            return True

    def test_api(self):
        """Test API endpoint."""
        self.log("Testing API...")

        # Give it a moment to start
        time.sleep(2)

        # Try to connect to port 8080
        result = self.send_cmd("netstat -tln | grep 8080 || ss -tln | grep 8080", timeout=5.0)

        if "8080" in result:
            self.log("API port 8080 is listening!", "PASS")
            return True
        else:
            self.log("API port not yet listening", "WARN")
            return False

    def show_next_steps(self):
        """Show how to start the application."""
        self.log("")
        self.log("=" * 70)
        self.log("Deployment Complete!")
        self.log("=" * 70)
        self.log("")
        self.log("Binary location: /opt/monitoring-control/bin/monitoring-control-system")
        self.log("Config location: /etc/monitoring-control/config.yaml")
        self.log("Startup script: /opt/monitoring-control/start.sh")
        self.log("")
        self.log("To start the application:")
        self.log("  /opt/monitoring-control/start.sh &")
        self.log("")
        self.log("To test the API:")
        self.log("  netstat -tln | grep 8080")
        self.log("  wget -qO- http://localhost:8080/api/health")
        self.log("")

    def deploy(self, run_test=False):
        """Execute full deployment."""
        try:
            if not self.connect():
                return False

            # Test board connectivity
            self.log("Testing board connectivity...")
            result = self.send_cmd("echo OK", timeout=3.0)
            if "OK" not in result:
                self.log("Board not responding", "ERROR")
                return False

            self.log("Board is ready")
            self.log("")

            # Setup directories
            self.setup_directories()
            self.log("")

            # Send binary
            binary_path = "/home/delvin/the_new_project/build-beaglebone/bin/monitoring-control-system"
            if not os.path.exists(binary_path):
                self.log(f"Binary not found: {binary_path}", "ERROR")
                return False

            self.send_binary_file(binary_path, "/opt/monitoring-control/bin/monitoring-control-system")
            self.log("")

            # Create configuration
            self.create_config_file()
            self.log("")

            # Create startup script
            self.create_startup_script()
            self.log("")

            # Verify
            self.log("Verifying installation...")
            result = self.send_cmd("ls -lh /opt/monitoring-control/bin/monitoring-control-system")
            self.log(f"Binary verified: {result.strip()}")
            self.log("")

            # Test
            if run_test:
                self.test_binary()
                self.test_api()

            self.show_next_steps()
            self.log("Deployment completed successfully!")
            return True

        except Exception as e:
            self.log(f"Deployment failed: {e}", "ERROR")
            import traceback
            traceback.print_exc()
            return False

        finally:
            self.cleanup()

    def cleanup(self):
        """Close serial connection."""
        if self.ser:
            self.ser.close()
            self.log("Serial connection closed")

def main():
    parser = argparse.ArgumentParser(
        description="Deploy to minimal BeagleBone (no tar required)",
        formatter_class=argparse.RawDescriptionHelpFormatter,
        epilog="""
Examples:
  python3 deploy-minimal.py
  python3 deploy-minimal.py --tty /dev/ttyUSB1
  python3 deploy-minimal.py --test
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
        "--test", "-t",
        action="store_true",
        help="Test binary and API after deployment"
    )
    parser.add_argument(
        "-v", "--verbose",
        action="store_true",
        help="Verbose output"
    )

    args = parser.parse_args()

    deployer = MinimalDeployer(args.tty, args.baud, args.verbose)
    success = deployer.deploy(run_test=args.test)

    sys.exit(0 if success else 1)

if __name__ == "__main__":
    main()
