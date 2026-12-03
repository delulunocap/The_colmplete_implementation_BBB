#!/usr/bin/env python3
"""
Deployment Diagnostics Tool for monitoring-control system

Checks:
- Binary integrity and type
- Service status
- Process running
- Logs and errors
- API connectivity
- Database
- Configuration
- Network
- Performance metrics

Usage:
  python3 diagnose-deployment.py <board-ip> [user]
  python3 diagnose-deployment.py 192.168.1.100 root
"""

import subprocess
import sys
import argparse
import json
from typing import Tuple, Optional, List

# Colors for output
class Color:
    GREEN = '\033[0;32m'
    RED = '\033[0;31m'
    YELLOW = '\033[1;33m'
    BLUE = '\033[0;34m'
    RESET = '\033[0m'

class Diagnostic:
    def __init__(self, board_ip: str, user: str = "root", timeout: int = 10):
        self.board_ip = board_ip
        self.user = user
        self.timeout = timeout
        self.passed = 0
        self.failed = 0
        self.warnings = 0
        self.results = []

    def log(self, msg: str, level: str = "INFO"):
        """Print log message with color."""
        if level == "PASS":
            print(f"{Color.GREEN}[✓]{Color.RESET} {msg}")
            self.passed += 1
        elif level == "FAIL":
            print(f"{Color.RED}[✗]{Color.RESET} {msg}")
            self.failed += 1
        elif level == "WARN":
            print(f"{Color.YELLOW}[⚠]{Color.RESET} {msg}")
            self.warnings += 1
        elif level == "INFO":
            print(f"{Color.BLUE}[i]{Color.RESET} {msg}")
        else:
            print(msg)

    def section(self, title: str):
        """Print section header."""
        print(f"\n{Color.BLUE}{'='*70}{Color.RESET}")
        print(f"{Color.BLUE}║{Color.RESET} {title}")
        print(f"{Color.BLUE}{'='*70}{Color.RESET}")

    def run_ssh(self, cmd: str) -> Tuple[int, str, str]:
        """Run command on board via SSH."""
        full_cmd = f"ssh -o ConnectTimeout=5 -o StrictHostKeyChecking=no {self.user}@{self.board_ip} {cmd}"
        try:
            result = subprocess.run(full_cmd, shell=True, capture_output=True, text=True, timeout=self.timeout)
            return result.returncode, result.stdout, result.stderr
        except subprocess.TimeoutExpired:
            return -1, "", "SSH timeout"
        except Exception as e:
            return -1, "", str(e)

    def check_connectivity(self):
        """Check SSH connectivity to board."""
        self.section("Network Connectivity")

        rc, stdout, stderr = self.run_ssh("echo OK")
        if rc == 0:
            self.log("SSH connection successful", "PASS")
            return True
        else:
            self.log(f"Cannot connect to {self.board_ip}: {stderr}", "FAIL")
            return False

    def check_binary(self):
        """Check binary file integrity."""
        self.section("Binary Verification")

        # Check file exists
        rc, stdout, stderr = self.run_ssh("test -f /opt/monitoring-control/bin/monitoring-control-system && echo EXISTS || echo MISSING")
        if "MISSING" in stdout:
            self.log("Binary file not found", "FAIL")
            return False
        self.log("Binary file exists", "PASS")

        # Check file type
        rc, stdout, stderr = self.run_ssh("file /opt/monitoring-control/bin/monitoring-control-system")
        if rc == 0:
            self.log(f"Binary type: {stdout.strip()}", "INFO")
            if "ELF" in stdout and "ARM" in stdout:
                self.log("Binary is correctly compiled for ARM", "PASS")
                return True
            elif "script" in stdout.lower() or "text" in stdout.lower():
                self.log("Binary appears to be corrupted or is a script!", "FAIL")
                return False
            else:
                self.log("Binary type unclear", "WARN")
                return True
        else:
            self.log("Could not determine binary type", "FAIL")
            return False

    def check_service_status(self):
        """Check systemd service status."""
        self.section("Service Status")

        rc, stdout, stderr = self.run_ssh("systemctl is-active monitoring-control")
        is_active = "active" in stdout.lower()

        if is_active:
            self.log("Service is ACTIVE", "PASS")
        else:
            self.log("Service is NOT active", "FAIL")

        # Get full status
        rc, stdout, stderr = self.run_ssh("systemctl status monitoring-control --no-pager")
        self.log(f"Service status:\n{stdout}", "INFO")

        return is_active

    def check_process(self):
        """Check if application process is running."""
        self.section("Process Status")

        rc, stdout, stderr = self.run_ssh("ps aux | grep -E '[m]onitoring-control-system'")

        if rc == 0 and stdout.strip():
            self.log("Process is running", "PASS")
            self.log(f"Process info:\n{stdout}", "INFO")

            # Get resource usage
            rc, stdout, stderr = self.run_ssh("ps aux | grep -E '[m]onitoring-control-system' | awk '{print \"CPU:\", $3\"% Memory:\", $4\"%\"}'")
            if stdout.strip():
                self.log(f"Resources: {stdout.strip()}", "INFO")

            return True
        else:
            self.log("Process is NOT running", "FAIL")
            return False

    def check_logs(self):
        """Check systemd logs for errors."""
        self.section("Service Logs")

        rc, stdout, stderr = self.run_ssh("journalctl -u monitoring-control -n 20 --no-pager")

        if stdout.strip():
            self.log("Recent logs:", "INFO")
            print(stdout)

            # Check for errors
            if "error" in stdout.lower() or "failed" in stdout.lower():
                self.log("Errors detected in logs", "WARN")
                return False
            else:
                self.log("No obvious errors in logs", "PASS")
                return True
        else:
            self.log("No logs available", "WARN")
            return False

    def check_api(self):
        """Check API endpoint."""
        self.section("API Connectivity")

        # Try curl first
        rc, stdout, stderr = self.run_ssh("curl -s -m 2 http://localhost:8080/api/health")

        if rc == 0 and stdout.strip():
            self.log("API is responding", "PASS")
            self.log(f"Response: {stdout[:100]}", "INFO")
            return True
        else:
            # Try wget
            rc, stdout, stderr = self.run_ssh("wget -q -O- -T 2 http://localhost:8080/api/health")
            if rc == 0 and stdout.strip():
                self.log("API is responding (via wget)", "PASS")
                self.log(f"Response: {stdout[:100]}", "INFO")
                return True
            else:
                self.log("API is not responding on port 8080", "WARN")

                # Check if port is listening
                rc, stdout, stderr = self.run_ssh("ss -tlnp | grep 8080")
                if stdout.strip():
                    self.log("Port 8080 is listening", "PASS")
                    return True
                else:
                    self.log("Port 8080 is NOT listening", "FAIL")
                    return False

    def check_database(self):
        """Check database file."""
        self.section("Database")

        rc, stdout, stderr = self.run_ssh("test -f /opt/monitoring-control/data/monitoring.db && echo EXISTS || echo MISSING")

        if "EXISTS" in stdout:
            self.log("Database file exists", "PASS")

            # Check size
            rc, stdout, stderr = self.run_ssh("ls -lh /opt/monitoring-control/data/monitoring.db")
            if stdout.strip():
                self.log(f"Database: {stdout.strip()}", "INFO")

            return True
        else:
            self.log("Database file not found", "WARN")
            return False

    def check_config(self):
        """Check configuration files."""
        self.section("Configuration")

        rc, stdout, stderr = self.run_ssh("ls -la /etc/monitoring-control/ 2>/dev/null || echo 'Config dir not found'")

        if "config.yaml" in stdout:
            self.log("Configuration files present", "PASS")
            return True
        else:
            self.log("Configuration may be missing", "WARN")
            return False

    def check_disk_space(self):
        """Check disk space."""
        self.section("Disk Space")

        rc, stdout, stderr = self.run_ssh("df /opt -h | tail -1")

        if stdout.strip():
            self.log(f"Disk usage: {stdout.strip()}", "INFO")

            # Extract percentage
            parts = stdout.strip().split()
            if len(parts) >= 5:
                usage_pct = int(parts[4].rstrip('%'))
                if usage_pct > 90:
                    self.log(f"WARNING: Only {100-usage_pct}% disk space free", "WARN")
                else:
                    self.log(f"Disk space OK ({100-usage_pct}% free)", "PASS")

            return True
        else:
            return False

    def check_memory(self):
        """Check available memory."""
        self.section("Memory")

        rc, stdout, stderr = self.run_ssh("free -h | grep Mem")

        if stdout.strip():
            self.log(f"Memory: {stdout.strip()}", "INFO")
            return True
        else:
            return False

    def diagnose_common_issues(self):
        """Diagnose common problems."""
        self.section("Common Issues Diagnosis")

        # Check if binary was corrupted during transfer
        rc, stdout, stderr = self.run_ssh("file /opt/monitoring-control/bin/monitoring-control-system | grep -i 'script\\|text'")
        if rc == 0 and stdout.strip():
            self.log("ISSUE: Binary appears to be corrupted (is text/script, not ELF)", "FAIL")
            self.log("SOLUTION: Redeploy using: python3 deploy-serial.py --package monitoring-control-beaglebone.tar.gz", "INFO")
            return False

        # Check if service is enabled
        rc, stdout, stderr = self.run_ssh("systemctl is-enabled monitoring-control")
        if "enabled" not in stdout.lower():
            self.log("ISSUE: Service is not enabled for auto-start", "WARN")
            self.log("SOLUTION: Run: systemctl enable monitoring-control", "INFO")

        # Check if port 8080 is in use by something else
        rc, stdout, stderr = self.run_ssh("ss -tlnp | grep 8080")
        if rc == 0 and "monitoring" not in stdout:
            self.log("ISSUE: Port 8080 in use by different process", "FAIL")
            self.log("SOLUTION: Kill other process or change port in config", "INFO")

        return True

    def print_summary(self):
        """Print diagnostic summary."""
        self.section("Summary")

        total = self.passed + self.failed + self.warnings
        print(f"\n{Color.GREEN}Passed:  {self.passed}{Color.RESET}")
        print(f"{Color.RED}Failed:  {self.failed}{Color.RESET}")
        print(f"{Color.YELLOW}Warnings: {self.warnings}{Color.RESET}")
        print(f"Total checks: {total}")

        print(f"\n{Color.BLUE}Overall Status:{Color.RESET}", end=" ")

        if self.failed == 0:
            print(f"{Color.GREEN}✓ HEALTHY{Color.RESET}")
            print("\nYour monitoring-control system is running correctly!")
            return True
        elif self.failed <= 2:
            print(f"{Color.YELLOW}⚠ ISSUES DETECTED{Color.RESET}")
            print("\nThere are some issues that should be fixed (see above)")
            return False
        else:
            print(f"{Color.RED}✗ CRITICAL ISSUES{Color.RESET}")
            print("\nSeveral critical issues detected. System may not be working.")
            return False

    def run_full_diagnostic(self):
        """Run all diagnostic checks."""
        print(f"\n{Color.BLUE}{'='*70}{Color.RESET}")
        print(f"{Color.BLUE}Monitoring-Control System Diagnostic{Color.RESET}")
        print(f"{Color.BLUE}Board: {self.board_ip}{Color.RESET}")
        print(f"{Color.BLUE}{'='*70}{Color.RESET}")

        if not self.check_connectivity():
            print(f"\n{Color.RED}Cannot connect to board. Stopping diagnostics.{Color.RESET}")
            return False

        self.check_binary()
        self.check_service_status()
        self.check_process()
        self.check_logs()
        self.check_api()
        self.check_database()
        self.check_config()
        self.check_disk_space()
        self.check_memory()
        self.diagnose_common_issues()

        return self.print_summary()

def main():
    parser = argparse.ArgumentParser(
        description="Diagnose monitoring-control deployment issues",
        formatter_class=argparse.RawDescriptionHelpFormatter,
        epilog="""
Examples:
  python3 diagnose-deployment.py 192.168.1.100
  python3 diagnose-deployment.py 192.168.1.100 root
  python3 diagnose-deployment.py beaglebone.local
        """
    )

    parser.add_argument("board_ip", help="BeagleBone board IP address or hostname")
    parser.add_argument("user", nargs="?", default="root", help="SSH user (default: root)")
    parser.add_argument("--timeout", type=int, default=10, help="SSH timeout in seconds (default: 10)")

    args = parser.parse_args()

    diagnostic = Diagnostic(args.board_ip, args.user, args.timeout)
    success = diagnostic.run_full_diagnostic()

    sys.exit(0 if success else 1)

if __name__ == "__main__":
    main()
