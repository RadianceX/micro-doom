#!/usr/bin/env python3
# Copyright (C) 2026 RadianceX
# SPDX-License-Identifier: GPL-2.0-or-later
"""Send a simulated Doom button press to the running firmware over UART."""

import argparse
import os
import select
import termios
import time


UART_BAUD = termios.B460800
BAUD_RATE = 460800
COMMANDS = ("BTN0", "BTN1", "ENTER", "ESCAPE")


def send_control(device, command, timeout):
    if command not in COMMANDS:
        raise ValueError(f"unsupported command {command!r}; choose from {', '.join(COMMANDS)}")

    fd = os.open(device, os.O_RDWR | os.O_NOCTTY | os.O_NONBLOCK)
    try:
        settings = termios.tcgetattr(fd)
        settings[0] = 0
        settings[1] = 0
        settings[2] = termios.CS8 | termios.CREAD | termios.CLOCAL
        settings[3] = 0
        settings[4] = UART_BAUD
        settings[5] = UART_BAUD
        settings[6][termios.VMIN] = 0
        settings[6][termios.VTIME] = 0
        termios.tcsetattr(fd, termios.TCSANOW, settings)
        termios.tcflush(fd, termios.TCIFLUSH)

        payload = (command + "\n").encode("ascii")
        deadline = time.monotonic() + timeout
        offset = 0
        while offset < len(payload):
            remaining = deadline - time.monotonic()
            if remaining <= 0:
                raise TimeoutError("timed out sending UART control command")
            _, writable, _ = select.select([], [fd], [], min(0.25, remaining))
            if writable:
                offset += os.write(fd, payload[offset:])

        marker = f"UART CONTROL: {command} queued".encode("ascii")
        response = bytearray()
        while marker not in response:
            remaining = deadline - time.monotonic()
            if remaining <= 0:
                raise TimeoutError(
                    f"firmware did not acknowledge {command}; received "
                    f"{response.decode('utf-8', errors='replace')!r}"
                )
            readable, _, _ = select.select([fd], [], [], min(0.25, remaining))
            if readable:
                chunk = os.read(fd, 4096)
                if not chunk:
                    raise RuntimeError("UART disconnected before command acknowledgement")
                response.extend(chunk)
                if b"UART CONTROL ERROR:" in response:
                    raise RuntimeError(response.decode("utf-8", errors="replace"))
    finally:
        os.close(fd)

    print(response.decode("utf-8", errors="replace"), end="")
    print(f"UART command {command} acknowledged at {BAUD_RATE} baud.")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("command", choices=COMMANDS,
                        help="simulated input: BTN0, BTN1, ENTER, or ESCAPE")
    parser.add_argument("--port", default=os.environ.get("DOOM_UART_PORT", "/dev/ttyACM0"),
                        help="KitProg UART device (default: $DOOM_UART_PORT or /dev/ttyACM0)")
    parser.add_argument("--timeout", type=float, default=5.0,
                        help="acknowledgement timeout (maximum 15 seconds)")
    args = parser.parse_args()
    if args.timeout <= 0 or args.timeout > 15:
        parser.error("--timeout must be positive and no more than 15 seconds")
    send_control(args.port, args.command, args.timeout)
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
