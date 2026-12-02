#!/usr/bin/env python3
"""
Deployment script for monitoring control system to BeagleBone board.
Transfers compiled binary, config files, and web assets via serial.
"""

import os
import sys
import base64
import time
import serial
import argparse
import hashlib
import json

class MonitoringSystemDeployer:
    def __init__(self, tty, baud, binary_path, config_dir="config", web_dir="web", verbose=False):
        self.tty = tty
        self.baud = baud
        self.binary_path = binary_path
        self.config_dir = config_dir
        self.web_dir = web_dir
        self.verbose = verbose
        self.ser = None
        self.deploy_base = "/opt/monitoring-control"

    def log(self, msg, level="INFO"):
        prefix = f"[{level}]"
        print(f"{prefix} {msg}", flush=True)

    def connect(self):
        """Establish serial connection to board."""
        try:
            self.log(f"Connecting to {self.tty} at {self.baud} baud...")
            self.ser = serial.Serial(self.tty, self.baud, timeout=1.0, write_timeout=10)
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
        if self.verbose:
            self.log(f"CMD: {cmd}", "DEBUG")
            self.log(f"RESP: {result[:300]}", "DEBUG")
        return result

    def transfer_file_via_base64(self, local_path, remote_path, file_desc="file"):
        """Transfer a file via base64 encoding over serial."""
        if not os.path.exists(local_path):
            self.log(f"{file_desc} not found: {local_path}", "ERROR")
            return False

        with open(local_path, "rb") as f:
            file_data = f.read()

        file_size = len(file_data)
        file_md5 = hashlib.md5(file_data).hexdigest()
        b64_data = base64.b64encode(file_data).decode("ascii")
        total = len(b64_data)

        self.log(f"Transferring {file_desc}...")
        self.log(f"  Local: {local_path}")
        self.log(f"  Remote: {remote_path}")
        self.log(f"  Size: {file_size} bytes")
        self.log(f"  MD5: {file_md5}")

        # Create remote directory
        remote_dir = os.path.dirname(remote_path)
        self.send_cmd(f"mkdir -p {remote_dir}", timeout=5.0)

        # Transfer via base64 heredoc
        self.ser.reset_input_buffer()
        self.ser.write(f"cat << 'FILE_EOF' | base64 -d > {remote_path}\n".encode())
        time.sleep(0.3)

        chunk_size = 256
        for i in range(0, total, chunk_size):
            chunk = b64_data[i:i+chunk_size]
            self.ser.write((chunk + "\n").encode())

            if i % (chunk_size * 128) == 0:
                progress = int(i * 100 / total) if total > 0 else 100
                self.log(f"Transfer progress: {progress}%")
            time.sleep(0.05)

        self.ser.write(b"FILE_EOF\n")
        time.sleep(2.0)

        # Verify transfer
        self.log("Verifying transfer...")
        result = self.send_cmd(f"ls -lh {remote_path}", timeout=5.0)
        self.log(f"{file_desc} info: {result.strip()}")

        return True

    def deploy_binary(self):
        """Deploy compiled binary to board."""
        binary_name = os.path.basename(self.binary_path)
        remote_bin = f"{self.deploy_base}/bin/{binary_name}"

        if not self.transfer_file_via_base64(self.binary_path, remote_bin, "binary"):
            return False

        # Set executable permission
        self.log("Setting executable permission...")
        self.send_cmd(f"chmod +x {remote_bin}", timeout=5.0)

        # Test execution (help)
        self.log("Testing binary execution...")
        result = self.send_cmd(f"{remote_bin} --help", timeout=5.0)

        success = False
        if "monitoring" in result.lower() or "sensor" in result.lower():
            self.log("Binary test successful")
            success = True
        elif "usage" in result.lower():
            self.log("Binary test successful - found usage info")
            success = True
        elif "segmentation" in result.lower() or "segfault" in result.lower():
            self.log("Binary test FAILED - Segmentation fault detected!", "ERROR")
            success = False
        else:
            self.log("Warning: Binary test inconclusive", "WARN")
            if self.verbose:
                self.log(f"Output: {result[:200]}", "DEBUG")
            success = False

        return success

    def deploy_config_files(self):
        """Deploy configuration files."""
        if not os.path.isdir(self.config_dir):
            self.log(f"Config directory not found: {self.config_dir}", "WARN")
            return True

        config_files = []
        for f in os.listdir(self.config_dir):
            if f.endswith(('.yaml', '.json', '.conf')):
                config_files.append(f)

        if not config_files:
            self.log("No configuration files found")
            return True

        self.log(f"Deploying {len(config_files)} configuration files...")

        for config_file in config_files:
            local_path = os.path.join(self.config_dir, config_file)
            remote_path = f"{self.deploy_base}/config/{config_file}"
            if not self.transfer_file_via_base64(local_path, remote_path, f"config: {config_file}"):
                return False

        return True

    def deploy_web_assets(self):
        """Deploy web UI assets."""
        if not os.path.isdir(self.web_dir):
            self.log(f"Web directory not found: {self.web_dir}", "WARN")
            return True

        self.log("Deploying web assets...")
        web_target = f"{self.deploy_base}/web"
        self.send_cmd(f"mkdir -p {web_target}", timeout=5.0)

        for root, dirs, files in os.walk(self.web_dir):
            for file in files:
                if file.endswith(('.html', '.css', '.js', '.json', '.png', '.ico')):
                    local_path = os.path.join(root, file)
                    rel_path = os.path.relpath(local_path, self.web_dir)
                    remote_path = f"{web_target}/{rel_path}"

                    self.log(f"Deploying web asset: {rel_path}")
                    if not self.transfer_file_via_base64(local_path, remote_path, f"web: {file}"):
                        return False

        return True

    def setup_systemd_service(self):
        """Create and enable systemd service for monitoring system."""
        self.log("Setting up systemd service...")

        binary_name = os.path.basename(self.binary_path)
        service_content = f"""[Unit]
Description=Monitoring and Control System
After=network.target

[Service]
Type=simple
User=root
WorkingDirectory={self.deploy_base}
ExecStart={self.deploy_base}/bin/{binary_name}
Restart=on-failure
RestartSec=10
StandardOutput=journal
StandardError=journal
SyslogIdentifier=monitoring-system

[Install]
WantedBy=multi-user.target
"""

        # Write service file via serial
        self.log("Creating systemd service file...")
        self.ser.reset_input_buffer()
        self.ser.write(b"cat << 'SERVICE_EOF' > /etc/systemd/system/monitoring-system.service\n")
        time.sleep(0.3)
        self.ser.write(service_content.encode())
        self.ser.write(b"SERVICE_EOF\n")
        time.sleep(1.0)

        # Enable service
        self.send_cmd("systemctl daemon-reload", timeout=5.0)
        self.send_cmd("systemctl enable monitoring-system.service", timeout=5.0)
        self.log("Service installed and enabled")

        return True

    def verify_deployment(self):
        """Verify deployment structure."""
        self.log("Verifying deployment...")

        checks = [
            (f"{self.deploy_base}/bin", "bin directory"),
            (f"{self.deploy_base}/config", "config directory"),
            (f"{self.deploy_base}/web", "web directory"),
        ]

        for path, desc in checks:
            result = self.send_cmd(f"ls -d {path} 2>/dev/null && echo OK || echo MISSING", timeout=5.0)
            if "OK" in result:
                self.log(f"✓ {desc} exists")
            else:
                self.log(f"✗ {desc} missing", "WARN")

        return True

    def cleanup(self):
        """Close serial connection."""
        if self.ser:
            self.ser.close()
            self.log("Connection closed")

    def deploy(self, with_service=False, start_service=False):
        """Execute full deployment."""
        try:
            self.connect()
            self.send_cmd("echo READY", timeout=3.0)

            # Deploy binary
            if not self.deploy_binary():
                self.log("Binary deployment failed", "ERROR")
                return 1

            # Deploy configuration
            if not self.deploy_config_files():
                self.log("Config deployment failed", "ERROR")
                return 1

            # Deploy web assets
            if not self.deploy_web_assets():
                self.log("Web deployment failed", "ERROR")
                return 1

            # Setup systemd service
            if with_service:
                if not self.setup_systemd_service():
                    self.log("Service setup failed", "ERROR")
                    return 1

            # Verify deployment
            self.verify_deployment()

            # Start service if requested
            if start_service and with_service:
                self.log("Starting monitoring system service...")
                self.send_cmd("systemctl start monitoring-system.service", timeout=5.0)
                time.sleep(2.0)
                result = self.send_cmd("systemctl status monitoring-system.service", timeout=5.0)
                if "active (running)" in result:
                    self.log("✓ Service is running")
                else:
                    self.log("Warning: Service status unclear", "WARN")

            self.log("Deployment completed successfully!")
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
        description="Deploy monitoring control system to BeagleBone board",
        formatter_class=argparse.RawDescriptionHelpFormatter,
        epilog="""
Examples:
  python3 deploy-to-board.py
  python3 deploy-to-board.py --tty /dev/ttyUSB0 --service
  python3 deploy-to-board.py --binary ./build/bin/monitoring-control-system --service --start -v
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
        default=os.environ.get("BINARY_PATH", "./build/bin/monitoring-control-system"),
        help="Path to compiled binary (default: ./build/bin/monitoring-control-system)"
    )
    parser.add_argument(
        "--config-dir",
        default="config",
        help="Configuration directory (default: config)"
    )
    parser.add_argument(
        "--web-dir",
        default="web",
        help="Web assets directory (default: web)"
    )
    parser.add_argument(
        "--service", "-s",
        action="store_true",
        help="Setup systemd service"
    )
    parser.add_argument(
        "--start",
        action="store_true",
        help="Start the service after deployment"
    )
    parser.add_argument(
        "-v", "--verbose",
        action="store_true",
        help="Verbose output"
    )

    args = parser.parse_args()

    deployer = MonitoringSystemDeployer(
        args.tty,
        args.baud,
        args.binary,
        args.config_dir,
        args.web_dir,
        args.verbose
    )
    return deployer.deploy(with_service=args.service, start_service=args.start)

if __name__ == "__main__":
    sys.exit(main())
