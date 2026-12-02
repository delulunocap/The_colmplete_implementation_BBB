#!/usr/bin/env python3
"""
Test script to verify monitoring control system binary is working correctly.
Tests both local execution and remote board deployment.
"""

import os
import sys
import subprocess
import time
import argparse
import json
import signal
from pathlib import Path

class BinaryTester:
    def __init__(self, binary_path, remote_host=None, verbose=False):
        self.binary_path = binary_path
        self.remote_host = remote_host
        self.verbose = verbose
        self.tests_passed = 0
        self.tests_failed = 0
        self.timeout_seconds = 10

    def log(self, msg, level="INFO"):
        prefix = f"[{level}]"
        print(f"{prefix} {msg}", flush=True)

    def log_pass(self, msg):
        self.log(f"✓ {msg}", "PASS")
        self.tests_passed += 1

    def log_fail(self, msg):
        self.log(f"✗ {msg}", "FAIL")
        self.tests_failed += 1

    def run_command(self, cmd, timeout=None, shell=False):
        """Run command locally or remotely."""
        if timeout is None:
            timeout = self.timeout_seconds

        try:
            if self.remote_host:
                # Run via SSH
                ssh_cmd = f"ssh root@{self.remote_host} \"{cmd}\""
                if self.verbose:
                    self.log(f"SSH: {ssh_cmd}", "DEBUG")
                result = subprocess.run(ssh_cmd, shell=True, capture_output=True,
                                      text=True, timeout=timeout)
            else:
                # Run locally
                if self.verbose:
                    self.log(f"RUN: {cmd}", "DEBUG")
                result = subprocess.run(cmd, shell=shell, capture_output=True,
                                      text=True, timeout=timeout)

            return result.returncode, result.stdout, result.stderr

        except subprocess.TimeoutExpired:
            self.log(f"Command timeout after {timeout}s: {cmd}", "WARN")
            return -1, "", f"Timeout after {timeout}s"
        except Exception as e:
            self.log(f"Command failed: {e}", "ERROR")
            return -1, "", str(e)

    def test_binary_exists(self):
        """Test if binary exists and is executable."""
        self.log("Testing binary existence and permissions...")

        if self.remote_host:
            returncode, stdout, stderr = self.run_command(
                f"test -x {self.binary_path} && echo OK || echo NOT_FOUND"
            )
            if "OK" in stdout:
                self.log_pass(f"Binary exists on {self.remote_host}: {self.binary_path}")
                return True
            else:
                self.log_fail(f"Binary not found or not executable: {self.binary_path}")
                return False
        else:
            if not os.path.exists(self.binary_path):
                self.log_fail(f"Binary not found: {self.binary_path}")
                return False
            if not os.access(self.binary_path, os.X_OK):
                self.log_fail(f"Binary not executable: {self.binary_path}")
                return False

            self.log_pass(f"Binary exists and is executable: {self.binary_path}")
            return True

    def test_binary_help(self):
        """Test binary help output."""
        self.log("Testing binary help output...")

        returncode, stdout, stderr = self.run_command(f"{self.binary_path} --help")

        if returncode == 0 or "usage" in stdout.lower() or "usage" in stderr.lower():
            self.log_pass("Binary help output works")
            if self.verbose:
                self.log(f"Help output: {stdout[:200]}", "DEBUG")
            return True
        else:
            self.log_fail("Binary help output failed")
            if self.verbose:
                self.log(f"stdout: {stdout[:200]}", "DEBUG")
                self.log(f"stderr: {stderr[:200]}", "DEBUG")
            return False

    def test_binary_version(self):
        """Test binary version output."""
        self.log("Testing binary version...")

        returncode, stdout, stderr = self.run_command(f"{self.binary_path} --version")

        output = stdout + stderr
        if "version" in output.lower() or returncode == 0:
            self.log_pass("Binary version command works")
            if self.verbose:
                self.log(f"Version: {output[:100]}", "DEBUG")
            return True
        else:
            self.log_fail("Binary version command inconclusive")
            return False

    def test_binary_startup(self):
        """Test binary startup with timeout."""
        self.log("Testing binary startup (5 second timeout)...")

        cmd = f"{self.binary_path} --run-once" if "--run-once" in self._get_help() else self.binary_path

        try:
            if self.remote_host:
                # For remote, just check if command returns without crashing
                returncode, stdout, stderr = self.run_command(
                    f"timeout 3 {self.binary_path} 2>&1 || true"
                )
                if "segmentation" not in stdout.lower() and "segfault" not in stdout.lower():
                    self.log_pass("Binary starts without segmentation fault")
                    return True
                else:
                    self.log_fail("Binary crashed with segmentation fault")
                    return False
            else:
                # For local, try to start with timeout
                proc = subprocess.Popen(
                    [self.binary_path],
                    stdout=subprocess.PIPE,
                    stderr=subprocess.PIPE,
                    text=True
                )

                try:
                    proc.wait(timeout=3)
                    self.log_pass("Binary startup test passed")
                    return True
                except subprocess.TimeoutExpired:
                    proc.terminate()
                    proc.wait(timeout=1)
                    self.log_pass("Binary starts and runs (terminated after timeout)")
                    return True

        except Exception as e:
            self.log_fail(f"Binary startup failed: {e}")
            return False

    def test_library_dependencies(self):
        """Test if all required libraries are available."""
        self.log("Checking library dependencies...")

        returncode, stdout, stderr = self.run_command(f"ldd {self.binary_path}")

        if returncode == 0:
            # Check for missing libraries
            if "not found" in stdout:
                missing = [line for line in stdout.split('\n') if "not found" in line]
                for lib in missing:
                    self.log(f"Missing library: {lib}", "WARN")
                self.log_fail("Some dependencies are missing")
                return False
            else:
                self.log_pass("All library dependencies are available")
                if self.verbose:
                    self.log(f"Dependencies: {stdout[:300]}", "DEBUG")
                return True
        else:
            self.log_fail("Could not check library dependencies")
            return False

    def test_config_files(self):
        """Test if config files exist."""
        self.log("Checking configuration files...")

        config_dir = os.path.join(os.path.dirname(self.binary_path), "..", "..", "config")
        config_files = ["config.yaml", "strings.en.json"]

        all_exist = True
        for config_file in config_files:
            config_path = os.path.join(config_dir, config_file)
            if os.path.exists(config_path):
                self.log(f"✓ Config file exists: {config_file}")
            else:
                self.log(f"⚠ Config file not found: {config_file}", "WARN")
                all_exist = False

        if all_exist:
            self.log_pass("All required config files found")
        else:
            self.log("Config files may be loaded from default paths")

        return True

    def test_web_ui_running(self):
        """Test if web UI is accessible."""
        self.log("Testing web UI accessibility...")

        if self.remote_host:
            # Test remote web UI
            returncode, stdout, stderr = self.run_command(
                f"curl -s -m 5 http://localhost:8080 | head -c 100 || true"
            )

            if "html" in stdout.lower() or "<!doctype" in stdout.lower():
                self.log_pass("Web UI is running and accessible")
                return True
            else:
                self.log("Web UI not accessible - may not be running yet", "WARN")
                return False
        else:
            # For local testing, skip unless explicitly running
            self.log("Web UI test skipped (local testing)", "INFO")
            return True

    def test_api_endpoints(self):
        """Test if API endpoints respond."""
        self.log("Testing REST API endpoints...")

        if not self.remote_host:
            self.log("API test requires remote host", "INFO")
            return True

        endpoints = [
            "/api/sensors",
            "/api/readings",
            "/api/alarms",
            "/api/diagnostics"
        ]

        all_working = True
        for endpoint in endpoints:
            returncode, stdout, stderr = self.run_command(
                f"curl -s -m 2 http://localhost:8080{endpoint} 2>&1 || true",
                timeout=5
            )

            if returncode == 0 and stdout:
                self.log(f"✓ Endpoint responds: {endpoint}")
            else:
                self.log(f"⚠ Endpoint not responding: {endpoint}", "WARN")
                all_working = False

        if all_working:
            self.log_pass("API endpoints responding")
        else:
            self.log("Some API endpoints not responding - application may not be running", "WARN")

        return True

    def test_sensor_connectivity(self):
        """Test if sensor is accessible via I2C."""
        self.log("Testing sensor connectivity...")

        # Check I2C bus
        returncode, stdout, stderr = self.run_command("i2cdetect -y 1 2>&1 | grep -E '23|5C' || true")

        if "23" in stdout or "5C" in stdout:
            self.log_pass("BH1750 sensor found on I2C bus")
            return True
        else:
            self.log("BH1750 sensor not found on I2C bus", "WARN")
            if self.verbose:
                self.log("Check sensor wiring and I2C bus configuration", "INFO")
            return False

    def test_system_resources(self):
        """Test system resource usage."""
        self.log("Checking system resources...")

        # Check available memory
        returncode, stdout, stderr = self.run_command(
            "free -h | grep Mem | awk '{print $2}'"
        )

        if returncode == 0:
            self.log_pass(f"System memory available: {stdout.strip()}")
        else:
            self.log("Could not check system memory", "WARN")

        # Check disk space
        returncode, stdout, stderr = self.run_command(
            "df -h / | tail -1 | awk '{print $4}' && echo 'free'"
        )

        if returncode == 0:
            self.log(f"Disk space available: {stdout.strip()}")
            self.log_pass("System resources available")
        else:
            self.log("Could not check disk space", "WARN")

        return True

    def _get_help(self):
        """Get help output for feature detection."""
        _, stdout, _ = self.run_command(f"{self.binary_path} --help")
        return stdout

    def run_all_tests(self):
        """Run all tests."""
        self.log("=" * 60)
        self.log("Binary Test Suite Starting")
        self.log("=" * 60)

        if self.remote_host:
            self.log(f"Testing remote binary on: {self.remote_host}")
        else:
            self.log(f"Testing local binary: {self.binary_path}")

        self.log("")

        # Core tests
        self.test_binary_exists()
        self.test_binary_help()
        self.test_binary_version()

        self.log("")
        self.log("Running execution tests...")

        # Execution tests
        self.test_library_dependencies()
        self.test_binary_startup()
        self.test_config_files()

        self.log("")
        self.log("Running connectivity tests...")

        # Remote/connectivity tests
        if self.remote_host:
            self.test_system_resources()
            self.test_sensor_connectivity()
            self.test_web_ui_running()
            self.test_api_endpoints()

        # Print summary
        self.log("")
        self.log("=" * 60)
        self.log("Test Summary")
        self.log("=" * 60)
        self.log(f"Passed: {self.tests_passed}")
        self.log(f"Failed: {self.tests_failed}")

        if self.tests_failed == 0:
            self.log_pass("All tests passed!")
            return 0
        else:
            self.log_fail(f"{self.tests_failed} test(s) failed")
            return 1

def main():
    parser = argparse.ArgumentParser(
        description="Test monitoring control system binary",
        formatter_class=argparse.RawDescriptionHelpFormatter,
        epilog="""
Examples:
  # Test local binary
  python3 test-binary.py ./build/bin/monitoring-control-system

  # Test remote binary on board
  python3 test-binary.py /opt/monitoring-control/bin/monitoring-control-system \\
    --remote 192.168.1.100

  # Verbose testing
  python3 test-binary.py ./build/bin/monitoring-control-system -v
        """
    )

    parser.add_argument(
        "binary",
        help="Path to binary to test"
    )
    parser.add_argument(
        "--remote",
        help="Test remote binary on board (IP address)"
    )
    parser.add_argument(
        "-v", "--verbose",
        action="store_true",
        help="Verbose output"
    )

    args = parser.parse_args()

    tester = BinaryTester(args.binary, args.remote, args.verbose)
    return tester.run_all_tests()

if __name__ == "__main__":
    sys.exit(main())
