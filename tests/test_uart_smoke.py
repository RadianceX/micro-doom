#!/usr/bin/env python3
# Copyright (C) 2026 RadianceX
# SPDX-License-Identifier: GPL-2.0-or-later
"""Verify bring-up self-tests from the KitProg UART using only the Python stdlib."""

import argparse
import os
import select
import sys
import termios
import time
import unittest


REQUIRED_MARKERS = (
    "micro-doom starting",
    "TEST PASS: TFT GPIO init",
    "TEST PASS: CapSense init",
    "TEST PASS: QSPI init",
    "TEST PASS: QSPI read bounds",
    "TEST PASS: QSPI JEDEC ID",
    "TEST PASS: TFT frame transfer",
    "TEST PASS: TFT pixel readback",
    "TEST PASS: QSPI read",
    "TEST PASS: QSPI WHX header",
    "TEST PASS: QSPI memory map enabled",
    "DOOM: starting engine",
    "DOOM: indexed video initialized",
)


def check_transcript(output):
    missing = [marker for marker in REQUIRED_MARKERS if marker not in output]
    failures = [
        line for line in output.splitlines()
        if "TEST FAIL:" in line or "failed:" in line.lower()
    ]
    return missing, failures


class TranscriptTests(unittest.TestCase):
    def test_accepts_complete_successful_boot(self):
        output = "\n".join(REQUIRED_MARKERS)
        self.assertEqual(([], []), check_transcript(output))

    def test_reports_missing_check_and_firmware_failure(self):
        output = "\n".join(REQUIRED_MARKERS[:-1] + ("TEST FAIL: QSPI read",))
        missing, failures = check_transcript(output)
        self.assertEqual(["DOOM: indexed video initialized"], missing)
        self.assertEqual(["TEST FAIL: QSPI read"], failures)

    def test_detects_runtime_peripheral_errors(self):
        output = "\n".join(REQUIRED_MARKERS + ("CapSense processing failed: 0x1",))
        missing, failures = check_transcript(output)
        self.assertEqual([], missing)
        self.assertEqual(["CapSense processing failed: 0x1"], failures)


def capture_uart(device, arm_delay, capture_seconds):
    fd = os.open(device, os.O_RDONLY | os.O_NOCTTY | os.O_NONBLOCK)
    try:
        settings = termios.tcgetattr(fd)
        settings[0] = 0
        settings[1] = 0
        settings[2] = termios.CS8 | termios.CREAD | termios.CLOCAL
        settings[3] = 0
        settings[4] = termios.B460800
        settings[5] = termios.B460800
        settings[6][termios.VMIN] = 0
        settings[6][termios.VTIME] = 0
        termios.tcsetattr(fd, termios.TCSANOW, settings)
        termios.tcflush(fd, termios.TCIFLUSH)

        print(
            f"UART monitor ready on {device} at 460800 baud; "
            f"program the board within {arm_delay:g}s.",
            flush=True,
        )
        time.sleep(arm_delay)

        output = bytearray()
        deadline = time.monotonic() + capture_seconds
        while time.monotonic() < deadline:
            readable, _, _ = select.select([fd], [], [], min(0.25, deadline - time.monotonic()))
            if readable:
                try:
                    output.extend(os.read(fd, 4096))
                except BlockingIOError:
                    continue
        return output.decode("utf-8", errors="replace")
    finally:
        os.close(fd)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--port", default=os.environ.get("DOOM_UART_PORT", "/dev/ttyACM0"),
                        help="KitProg UART device (default: $DOOM_UART_PORT or /dev/ttyACM0)")
    parser.add_argument("--arm-delay", type=float, default=5.0,
                        help="seconds to wait before starting UART capture")
    parser.add_argument("--capture-seconds", type=float, default=12.0,
                        help="duration to capture UART output")
    parser.add_argument("--unit", action="store_true",
                        help="run transcript validator unit tests without hardware")
    args = parser.parse_args()

    if args.unit:
        suite = unittest.defaultTestLoader.loadTestsFromTestCase(TranscriptTests)
        result = unittest.TextTestRunner(verbosity=2).run(suite)
        return 0 if result.wasSuccessful() else 1

    if args.arm_delay < 0 or args.capture_seconds <= 0:
        parser.error("--arm-delay must be nonnegative and --capture-seconds must be positive")
    if args.arm_delay + args.capture_seconds > 60:
        parser.error("UART smoke-test duration must not exceed 60 seconds")

    output = capture_uart(args.port, args.arm_delay, args.capture_seconds)
    print("\n--- UART output ---")
    print(output, end="" if output.endswith("\n") else "\n")
    missing, failures = check_transcript(output)
    if missing or failures:
        if missing:
            print("Missing expected checks: " + ", ".join(missing), file=sys.stderr)
        if failures:
            print("Firmware reported failures: " + " | ".join(failures), file=sys.stderr)
        return 1

    print("UART smoke test passed: all startup checks were observed.")
    return 0


if __name__ == "__main__":
    sys.exit(main())
