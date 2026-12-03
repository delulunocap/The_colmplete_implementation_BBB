#!/usr/bin/env python3
"""
Deploy monitoring-control system to BeagleBone via serial connection.

Transfers the binary over /dev/ttyUSB0 using base64 encoding and sets up
systemd service for automatic management.

Environment variables:
  BOARD_TTY   - Serial device path (default: /dev/ttyUSB0)
  BOARD_BAUD  - Serial baud rate (default: 115200)
  BINARY_PATH - Path to compiled binary (default: ./build-arm/bin/monitoring-control-system)
"""

import os
import sys
import base64
import time
import serial
import argparse
import tarfile
import tempfile
import shutil

class SerialDeployer:
    def __init__(self, tty, baud, binary_path=None, package_path=None, verbose=False):
        self.tty = tty
        self.baud = baud
        self.binary_path = binary_path
        self.package_path = package_path
        self.verbose = verbose
        self.ser = None

    def log(self, msg, level="INFO"):
        prefix = f"[{level}]"
        print(f"{prefix} {msg}", flush=True)

    def connect(self):
        """Establish serial connection to board."""
        try:
            self.log(f"Connecting to {self.tty} at {self.baud} baud...")
            self.ser = serial.Serial(self.tty, self.baud, timeout=0.5, write_timeout=10)
            time.sleep(0.5)
            self.log("Connected")
        except Exception as e:
            self.log(f"Failed to connect: {e}", "ERROR")
            sys.exit(1)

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
        if self.verbose:
            self.log(f"CMD: {cmd}", "DEBUG")
            self.log(f"RESP: {result[:200]}", "DEBUG")
        return result

    def send_binary(self, local_path, remote_path):
        """Send binary file via base64 encoding."""
        if not os.path.exists(local_path):
            self.log(f"File not found: {local_path}", "ERROR")
            sys.exit(1)

        with open(local_path, "rb") as f:
            file_data = f.read()

        b64_data = base64.b64encode(file_data).decode("ascii")
        total = len(b64_data)

        self.log(f"Transferring {os.path.basename(local_path)} ({len(file_data)} bytes, {total} b64 chars)...")

        # Create destination directory
        remote_dir = os.path.dirname(remote_path)
        self.log(f"Creating directory: {remote_dir}")
        self.send_cmd(f"mkdir -p {remote_dir}")

        # Transfer binary via base64 heredoc
        self.log("Sending binary via serial (base64 encoded)...")
        self.ser.reset_input_buffer()
        self.ser.write(f"cat << 'BINARY_EOF' | base64 -d > {remote_path}\n".encode())
        time.sleep(0.3)

        chunk_size = 512
        for i in range(0, total, chunk_size):
            chunk = b64_data[i:i+chunk_size]
            self.ser.write((chunk + "\n").encode())

            if i % (chunk_size * 64) == 0:  # Progress every ~32KB
                progress = int(i * 100 / total)
                self.log(f"Transfer progress: {progress}%")
            time.sleep(0.01)

        self.ser.write(b"BINARY_EOF\n")
        time.sleep(2.0)
        result = self.send_cmd("echo BINARY_TRANSFER_DONE", timeout=15.0)

        if "BINARY_TRANSFER_DONE" not in result:
            self.log("Warning: Binary transfer may have been incomplete", "WARN")

        # Set executable permission
        self.log(f"Setting executable permission: {remote_path}")
        self.send_cmd(f"chmod +x {remote_path}")

        # Verify file on board
        self.log("Verifying binary on board...")
        result = self.send_cmd(f"ls -lh {remote_path}")
        self.log(f"Binary info: {result.strip()}")

        return True

    def setup_systemd_service(self):
        """Configure systemd service for monitoring-control."""
        self.log("Setting up systemd service...")

        install_dir = "/opt/monitoring-control"
        service_name = "monitoring-control"

        # Create systemd service file content
        service_content = f"""[Unit]
Description=Monitoring Control System
After=network.target

[Service]
Type=simple
User=root
WorkingDirectory={install_dir}
ExecStart={install_dir}/bin/monitoring-control-system
Restart=on-failure
RestartSec=10
StandardOutput=journal
StandardError=journal
SyslogIdentifier={service_name}

[Install]
WantedBy=multi-user.target
"""

        # Create service file on board via heredoc
        self.log(f"Creating systemd service file: /etc/systemd/system/{service_name}.service")
        self.ser.reset_input_buffer()
        self.ser.write(f"cat > /tmp/{service_name}.service << 'SERVICE_EOF'\n".encode())
        time.sleep(0.2)

        for line in service_content.split('\n'):
            self.ser.write((line + "\n").encode())
            time.sleep(0.01)

        self.ser.write(b"SERVICE_EOF\n")
        time.sleep(0.5)
        self.send_cmd("echo SERVICE_WRITTEN")

        # Move to systemd directory
        self.log("Installing service to systemd...")
        self.send_cmd(f"cp /tmp/{service_name}.service /etc/systemd/system/")
        self.send_cmd("systemctl daemon-reload")

        # Enable and start service
        self.log("Enabling service on boot...")
        self.send_cmd(f"systemctl enable {service_name}")

        self.log("Starting service...")
        result = self.send_cmd(f"systemctl start {service_name}")

        time.sleep(2)
        status = self.send_cmd(f"systemctl is-active {service_name}", timeout=5.0)
        if "active" in status.lower():
            self.log("Service is running!", "SUCCESS")
            return True
        else:
            self.log("Service may not have started. Checking logs...", "WARN")
            logs = self.send_cmd(f"journalctl -u {service_name} -n 10", timeout=5.0)
            self.log(f"Service logs:\n{logs}")
            return False

    def test_api(self):
        """Test API endpoint on board."""
        self.log("Testing API endpoint...")
        result = self.send_cmd("curl -s http://localhost:8080/api/health | head -20", timeout=5.0, check_prompt=False)

        if result:
            self.log("API test output:")
            print(result)
            if "ok" in result.lower() or "healthy" in result.lower():
                self.log("API is responding!", "SUCCESS")
                return True

        self.log("API may not be ready yet", "WARN")
        return False

    def cleanup(self):
        """Close serial connection."""
        if self.ser:
            self.ser.close()
            self.log("Connection closed")

    def deploy(self, run_test=False):
        """Execute full deployment."""
        try:
            self.connect()
            self.log("Waiting for board prompt...")
            self.send_cmd("echo READY", timeout=3.0)
            self.log("Board is ready")

            # Deploy binary or extract package
            if self.package_path:
                self.log("Extracting package on board...")
                self.send_binary(self.package_path, "/tmp/monitoring-control.tar.gz")
                self.send_cmd("cd /opt && tar -xzf /tmp/monitoring-control.tar.gz")
                self.send_cmd("rm /tmp/monitoring-control.tar.gz")
            else:
                self.send_binary(self.binary_path, "/opt/monitoring-control/bin/monitoring-control-system")

            # Setup systemd service
            self.setup_systemd_service()

            # Verify binary
            self.log("Verifying binary...")
            result = self.send_cmd("/opt/monitoring-control/bin/monitoring-control-system --version || echo 'No version flag'", timeout=5.0)
            self.log(f"Binary info: {result.strip()}")

            if run_test:
                time.sleep(2.0)
                self.test_api()

            self.log("Deployment completed successfully!", "SUCCESS")
            return 0

        except Exception as e:
            self.log(f"Deployment failed: {e}", "ERROR")
            import traceback
            traceback.print_exc()
            return 1
        finally:
            self.cleanup()

def main():
    parser = argparse.ArgumentParser(
        description="Deploy monitoring-control system to BeagleBone via serial",
        formatter_class=argparse.RawDescriptionHelpFormatter,
        epilog="""
Examples:
  python3 deploy-serial.py --package monitoring-control-beaglebone.tar.gz
  python3 deploy-serial.py --binary ./build-arm/bin/monitoring-control-system
  python3 deploy-serial.py --package monitoring-control-beaglebone.tar.gz --test
  python3 deploy-serial.py --tty /dev/ttyUSB0 --baud 115200 --package monitoring-control-beaglebone.tar.gz -v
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
        "--binary",
        default=os.environ.get("BINARY_PATH", None),
        help="Path to compiled binary"
    )
    parser.add_argument(
        "--package",
        default=None,
        help="Path to deployment package (tar.gz)"
    )
    parser.add_argument(
        "--test", "-t",
        action="store_true",
        help="Run API test after deployment"
    )
    parser.add_argument(
        "-v", "--verbose",
        action="store_true",
        help="Verbose output"
    )

    args = parser.parse_args()

    if not args.binary and not args.package:
        # Try default package location
        default_package = "monitoring-control-beaglebone.tar.gz"
        if os.path.exists(default_package):
            args.package = default_package
        else:
            parser.error("Must specify either --binary or --package")

    deployer = SerialDeployer(args.tty, args.baud, args.binary, args.package, args.verbose)
    return deployer.deploy(run_test=args.test)

if __name__ == "__main__":
    sys.exit(main())
