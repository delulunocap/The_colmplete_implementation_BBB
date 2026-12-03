#!/usr/bin/env python3
"""
Comprehensive binary diagnostic tool

Analyzes the monitoring-control binary to identify why it won't run,
checks dependencies, and suggests fixes.
"""

import os
import sys
import serial
import time
import argparse

class Color:
    GREEN = '\033[0;32m'
    RED = '\033[0;31m'
    YELLOW = '\033[1;33m'
    BLUE = '\033[0;34m'
    CYAN = '\033[0;36m'
    RESET = '\033[0m'

class BinaryDiagnostic:
    def __init__(self, tty, baud):
        self.tty = tty
        self.baud = baud
        self.ser = None
        self.issues = []
        self.solutions = []

    def log(self, msg, level="INFO"):
        """Print colored log message."""
        if level == "PASS":
            print(f"{Color.GREEN}[✓]{Color.RESET} {msg}")
        elif level == "FAIL":
            print(f"{Color.RED}[✗]{Color.RESET} {msg}")
        elif level == "WARN":
            print(f"{Color.YELLOW}[!]{Color.RESET} {msg}")
        elif level == "INFO":
            print(f"{Color.BLUE}[i]{Color.RESET} {msg}")
        elif level == "DATA":
            print(msg)
        else:
            print(msg)

    def header(self, title):
        """Print section header."""
        print(f"\n{Color.CYAN}{'='*70}{Color.RESET}")
        print(f"{Color.CYAN}{title}{Color.RESET}")
        print(f"{Color.CYAN}{'='*70}{Color.RESET}\n")

    def connect(self):
        """Establish serial connection."""
        try:
            self.ser = serial.Serial(self.tty, self.baud, timeout=0.5, write_timeout=10)
            time.sleep(0.5)
            self.log("Connected to board", "PASS")
            return True
        except Exception as e:
            self.log(f"Failed to connect: {e}", "FAIL")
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

    def test_binary_type(self):
        """Test 1: Check binary type and architecture."""
        self.header("Test 1: Binary Type & Architecture")

        binary = "/opt/monitoring-control/bin/monitoring-control-system"

        # Check if file exists
        result = self.send_cmd(f"test -f {binary} && echo EXISTS || echo MISSING")
        if "MISSING" in result:
            self.log("Binary file NOT found", "FAIL")
            self.issues.append("Binary file missing")
            return False

        self.log(f"Binary file exists ({binary})", "PASS")

        # Get file size
        result = self.send_cmd(f"ls -lh {binary}")
        print(result)

        # Try file command
        result = self.send_cmd(f"file {binary}")
        if "file: not found" in result.lower():
            self.log("'file' command not available on board (normal for minimal systems)", "WARN")

            # Try with head to check magic bytes
            result = self.send_cmd(f"head -c 4 {binary} | od -x | head -1")
            if "7f45" in result or "457f" in result:  # ELF magic bytes
                self.log("Binary appears to be ELF format (magic bytes detected)", "PASS")
            else:
                self.log("Binary may not be valid ELF", "WARN")
                self.issues.append("Binary may be corrupted")
        else:
            print(result)
            if "ELF" in result and "ARM" in result:
                self.log("Binary is properly formatted ARM ELF", "PASS")
            elif "ELF" in result:
                self.log("Binary is ELF but architecture unclear", "WARN")
                self.issues.append("Binary architecture may be wrong")
            else:
                self.log("Binary is NOT an ELF file", "FAIL")
                self.issues.append("Binary is not valid ELF format")
                return False

        return True

    def test_permissions(self):
        """Test 2: Check file permissions."""
        self.header("Test 2: File Permissions")

        binary = "/opt/monitoring-control/bin/monitoring-control-system"
        result = self.send_cmd(f"ls -l {binary}")
        print(result)

        if "-rwx" in result:
            self.log("Binary is executable", "PASS")
            return True
        else:
            self.log("Binary is NOT executable", "FAIL")
            self.issues.append("Binary not executable - need: chmod +x")
            self.solutions.append("chmod +x /opt/monitoring-control/bin/monitoring-control-system")
            return False

    def test_dependencies(self):
        """Test 3: Check required libraries."""
        self.header("Test 3: Required Libraries (Dependencies)")

        binary = "/opt/monitoring-control/bin/monitoring-control-system"

        # Try ldd
        result = self.send_cmd(f"ldd {binary} 2>&1")
        print(result)

        if "not a dynamic executable" in result.lower():
            self.log("Binary is statically linked (no external libraries needed)", "PASS")
            return True
        elif "not found" in result.lower() or "cannot access" in result.lower():
            self.log("ldd command not available (normal for minimal systems)", "WARN")
        elif "=>" in result:
            if "not found" in result:
                self.log("Binary has MISSING dependencies", "FAIL")
                self.issues.append("Missing runtime libraries")
                return False
            else:
                self.log("All dependencies appear to be found", "PASS")
                return True

        # Fallback: try to run with detailed error
        self.log("\nTrying alternate method - LD_DEBUG...", "INFO")
        self.ser.reset_input_buffer()
        self.ser.write(b"LD_DEBUG=libs /opt/monitoring-control/bin/monitoring-control-system 2>&1 | head -20\r")

        buf = b""
        start = time.time()
        while time.time() - start < 3:
            chunk = self.ser.read(4096)
            if chunk:
                buf += chunk
            time.sleep(0.1)

        result = buf.decode("utf-8", "replace").replace("\r", "")
        if result.strip():
            print(result[:800])
            if "cannot open" in result.lower() or "not found" in result.lower():
                self.log("Missing library detected in LD_DEBUG output", "FAIL")
                self.issues.append("Missing runtime library")
                return False

        return True

    def test_system_libraries(self):
        """Test 4: Check available system libraries."""
        self.header("Test 4: Available System Libraries")

        self.log("Checking /lib directory...", "INFO")
        result = self.send_cmd("ls -la /lib/ 2>/dev/null | head -20")
        print(result)

        self.log("\nSearching for libc...", "INFO")
        result = self.send_cmd("find /lib /usr/lib -name 'libc*' 2>/dev/null")
        if result.strip():
            self.log("libc found:", "PASS")
            print(result)
        else:
            self.log("libc NOT found on system", "FAIL")
            self.issues.append("System libc (C library) not installed")
            self.solutions.append("Binary needs to be statically linked or libc needs to be installed")

        self.log("\nSearching for libstdc++...", "INFO")
        result = self.send_cmd("find /lib /usr/lib -name 'libstdc++*' 2>/dev/null")
        if result.strip():
            self.log("libstdc++ found:", "PASS")
            print(result)
        else:
            self.log("libstdc++ NOT found", "WARN")
            self.issues.append("C++ standard library not installed")

    def test_architecture_match(self):
        """Test 5: Check if binary architecture matches system."""
        self.header("Test 5: Architecture Compatibility")

        self.log("System architecture:", "INFO")
        result = self.send_cmd("uname -m")
        print(result)

        if "armv7" in result.lower() or "armv6" in result.lower() or "arm" in result.lower():
            self.log("System is ARM (expected for BeagleBone)", "PASS")
        else:
            self.log("System is NOT ARM", "FAIL")
            self.issues.append("System architecture mismatch")
            return False

        # Try to check binary with readelf
        self.log("\nBinary architecture details:", "INFO")
        result = self.send_cmd("readelf -h /opt/monitoring-control/bin/monitoring-control-system 2>/dev/null | grep -E '(Machine|Class|OS/ABI)' || echo 'readelf not available'")
        print(result)

        return True

    def test_execution(self):
        """Test 6: Try to execute binary with timeout."""
        self.header("Test 6: Execution Test")

        self.log("Attempting to run binary (5 second timeout)...", "INFO")
        self.log("If this fails, error message will be shown below:\n", "INFO")

        self.ser.reset_input_buffer()
        self.ser.write(b"timeout 5 /opt/monitoring-control/bin/monitoring-control-system 2>&1 || true\r")

        buf = b""
        start = time.time()
        while time.time() - start < 7:
            chunk = self.ser.read(4096)
            if chunk:
                buf += chunk
                # Print in real-time
                print(chunk.decode("utf-8", "replace"), end="", flush=True)
            time.sleep(0.1)

        result = buf.decode("utf-8", "replace").replace("\r", "")

        if "No such file or directory" in result:
            self.log("\n❌ Error: 'No such file or directory'", "FAIL")
            self.log("This means: Binary format recognized but can't find required libraries", "INFO")
            self.issues.append("Missing runtime library or loader")
            self.solutions.append("Rebuild binary with static linking: -DCMAKE_EXE_LINKER_FLAGS=-static")
            return False
        elif "Permission denied" in result:
            self.log("\n❌ Error: 'Permission denied'", "FAIL")
            self.issues.append("Binary not executable")
            self.solutions.append("chmod +x /opt/monitoring-control/bin/monitoring-control-system")
            return False
        elif "not found" in result.lower():
            self.log("\n❌ Binary not found or not executable", "FAIL")
            self.issues.append("Binary missing or corrupted")
            return False
        elif result.strip():
            # Binary produced some output
            if "error" in result.lower() or "fail" in result.lower():
                self.log("\n⚠️ Binary ran but produced errors (see above)", "WARN")
                self.issues.append("Application startup error (see output above)")
                return False
            else:
                self.log("\n✓ Binary executed successfully", "PASS")
                return True
        else:
            self.log("\n⚠️ Binary completed with no output", "WARN")
            return True

    def suggest_solutions(self):
        """Test 7: Suggest solutions based on findings."""
        self.header("Test 7: Recommended Solutions")

        if not self.issues:
            self.log("No issues detected! Binary should work.", "PASS")
            return

        self.log(f"Found {len(self.issues)} issue(s):\n", "WARN")

        for i, issue in enumerate(self.issues, 1):
            print(f"{i}. {issue}")

        if self.solutions:
            self.log(f"\nRecommended fixes:\n", "INFO")
            for i, solution in enumerate(self.solutions, 1):
                print(f"{i}. {solution}")

        # Generic solutions
        self.log("\nGeneric solutions for minimal systems:\n", "INFO")

        print("Option A: Rebuild with static linking (RECOMMENDED)")
        print("  cd /home/delvin/the_new_project")
        print("  mkdir -p build-beaglebone-static")
        print("  cd build-beaglebone-static")
        print("  cmake -DCMAKE_BUILD_TYPE=Release \\")
        print("    -DENABLE_CROSS_COMPILE=ON \\")
        print("    -DCMAKE_EXE_LINKER_FLAGS='-static-libgcc -static-libstdc++' \\")
        print("    ..")
        print("  make -j1")
        print("  python3 ../scripts/deploy-minimal.py --test")
        print()

        print("Option B: Install missing libraries on board")
        print("  opkg install libc6 libstdc++6")
        print("  # or")
        print("  apt-get install libc6 libstdc++6")
        print()

        print("Option C: Check if binary was transferred correctly")
        print("  python3 scripts/deploy-minimal.py --test")

    def run_full_diagnostic(self):
        """Run all diagnostic tests."""
        print(f"\n{Color.CYAN}{'='*70}{Color.RESET}")
        print(f"{Color.CYAN}Binary Diagnostic Tool{Color.RESET}")
        print(f"{Color.CYAN}Time: {time.strftime('%Y-%m-%d %H:%M:%S')}{Color.RESET}")
        print(f"{Color.CYAN}{'='*70}{Color.RESET}")

        if not self.connect():
            return False

        try:
            # Run all tests
            self.test_binary_type()
            self.test_permissions()
            self.test_dependencies()
            self.test_system_libraries()
            self.test_architecture_match()
            self.test_execution()
            self.suggest_solutions()

            # Final summary
            self.header("Summary")
            if self.issues:
                print(f"{Color.RED}Issues detected: {len(self.issues)}{Color.RESET}\n")
                for issue in self.issues:
                    print(f"  • {issue}")
                print(f"\n{Color.YELLOW}Recommendation: See solutions above{Color.RESET}")
                return False
            else:
                print(f"{Color.GREEN}✓ No issues detected{Color.RESET}")
                return True

        finally:
            if self.ser:
                self.ser.close()
                self.log("Connection closed", "INFO")

def main():
    parser = argparse.ArgumentParser(
        description="Comprehensive binary diagnostic tool",
        formatter_class=argparse.RawDescriptionHelpFormatter,
        epilog="""
Examples:
  python3 diagnose-binary.py
  python3 diagnose-binary.py --tty /dev/ttyUSB0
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

    args = parser.parse_args()

    diagnostic = BinaryDiagnostic(args.tty, args.baud)
    success = diagnostic.run_full_diagnostic()

    sys.exit(0 if success else 1)

if __name__ == "__main__":
    main()
