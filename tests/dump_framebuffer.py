#!/usr/bin/env python3
# Copyright (C) 2026 RadianceX
# SPDX-License-Identifier: GPL-2.0-or-later
"""Request the live Doom framebuffer over UART and save it as an indexed PNG."""

import argparse
from collections import Counter
import os
from pathlib import Path
import select
import struct
import termios
import time
import unittest
import zlib


ROOT = Path(__file__).resolve().parents[1]
WIDTH = 320
HEIGHT = 200
FRAME_HEIGHTS = (200, 216)  # 2D screens, and a level with the taller view
PIXEL_COUNT = WIDTH * HEIGHT
PALETTE_SIZE = 256 * 3
UART_BAUD = termios.B460800


def validate_screen_content(pixels, width=WIDTH, height=HEIGHT):
    if len(pixels) != width * height:
        raise ValueError(f"expected {width * height} pixels, got {len(pixels)}")
    counts = Counter(pixels)
    unique_colors = len(counts)
    varied_fraction = (len(pixels) - max(counts.values())) / len(pixels)
    if unique_colors < 8 or varied_fraction < 0.02:
        raise ValueError(
            f"framebuffer appears blank: {unique_colors} palette indices, "
            f"{varied_fraction:.1%} pixels differ from the most common index"
        )
    return unique_colors, varied_fraction


def png_chunk(kind, data):
    return (
        struct.pack(">I", len(data))
        + kind
        + data
        + struct.pack(">I", zlib.crc32(kind + data) & 0xFFFFFFFF)
    )


def write_indexed_png(path, pixels, palette, width=WIDTH, height=HEIGHT):
    if len(pixels) != width * height:
        raise ValueError(f"expected {width * height} pixels, got {len(pixels)}")
    if len(palette) != PALETTE_SIZE:
        raise ValueError(f"expected {PALETTE_SIZE} palette bytes, got {len(palette)}")
    scanlines = b"".join(
        b"\x00" + pixels[y * width : (y + 1) * width]
        for y in range(height)
    )
    header = struct.pack(">IIBBBBB", width, height, 8, 3, 0, 0, 0)
    path.write_bytes(
        b"\x89PNG\r\n\x1a\n"
        + png_chunk(b"IHDR", header)
        + png_chunk(b"PLTE", palette)
        + png_chunk(b"IDAT", zlib.compress(scanlines))
        + png_chunk(b"IEND", b"")
    )


class UARTReader:
    def __init__(self, fd):
        self.fd = fd
        self.pending = bytearray()

    def _receive(self, deadline):
        remaining = deadline - time.monotonic()
        if remaining <= 0:
            raise TimeoutError("timed out while reading framebuffer from UART")
        readable, _, _ = select.select([self.fd], [], [], min(0.25, remaining))
        if readable:
            data = os.read(self.fd, 4096)
            if not data:
                raise RuntimeError("UART disconnected during framebuffer capture")
            self.pending.extend(data)

    def read_until(self, marker, deadline):
        while True:
            index = self.pending.find(marker)
            if index >= 0:
                end = index + len(marker)
                result = bytes(self.pending[:end])
                del self.pending[:end]
                return result
            self._receive(deadline)

    def read_exact(self, size, deadline):
        while len(self.pending) < size:
            self._receive(deadline)
        result = bytes(self.pending[:size])
        del self.pending[:size]
        return result


def write_request(fd, data, deadline):
    offset = 0
    while offset < len(data):
        remaining = deadline - time.monotonic()
        if remaining <= 0:
            raise TimeoutError("timed out requesting framebuffer over UART")
        _, writable, _ = select.select([], [fd], [], min(0.25, remaining))
        if writable:
            offset += os.write(fd, data[offset:])


def open_uart(device):
    """Open the KitProg UART raw at 460800 baud, non-blocking, with buffers flushed."""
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
        termios.tcflush(fd, termios.TCIOFLUSH)
    except BaseException:
        os.close(fd)
        raise
    return fd


def capture_framebuffer(device, output, raw_output, timeout):
    deadline = time.monotonic() + timeout
    fd = open_uart(device)
    try:
        reader = UARTReader(fd)
        write_request(fd, b"F", deadline)
        reader.read_until(b"FRAMEBUFFER ", deadline)
        header = reader.read_until(b"\r\n", deadline)
        fields = header.decode("ascii").strip().split()
        if len(fields) != 4:
            raise RuntimeError(f"invalid framebuffer header: {fields!r}")
        width, height, pixel_count, palette_size = map(int, fields)
        if width != WIDTH or height not in FRAME_HEIGHTS:
            raise RuntimeError(
                f"unexpected framebuffer dimensions {width}x{height}; "
                f"expected {WIDTH}x{FRAME_HEIGHTS[0]} or {WIDTH}x{FRAME_HEIGHTS[1]}"
            )
        if pixel_count != width * height or palette_size != PALETTE_SIZE:
            raise RuntimeError(
                f"invalid framebuffer sizes: {pixel_count} pixels, "
                f"{palette_size} palette bytes"
            )

        pixels = reader.read_exact(pixel_count, deadline)
        palette = reader.read_exact(palette_size, deadline)
        reader.read_until(b"FRAMEBUFFER_END\r\n", deadline)
    finally:
        os.close(fd)

    unique_colors, varied_fraction = validate_screen_content(pixels, width, height)
    output.parent.mkdir(parents=True, exist_ok=True)
    raw_output.parent.mkdir(parents=True, exist_ok=True)
    raw_output.write_bytes(pixels)
    write_indexed_png(output, pixels, palette, width, height)
    print(f"Captured {width}x{height} indexed framebuffer ({pixel_count} bytes).")
    print(
        f"Screen-content check: {unique_colors} palette indices; "
        f"{varied_fraction:.1%} non-dominant pixels."
    )
    print(f"Raw framebuffer: {raw_output}")
    print(f"Color PNG: {output}")
    print("SCREEN TEST PASS: framebuffer contains visible Doom content.")


class FramebufferTests(unittest.TestCase):
    def test_rejects_uniform_blank_frame(self):
        with self.assertRaisesRegex(ValueError, "appears blank"):
            validate_screen_content(bytes(PIXEL_COUNT))

    def test_accepts_frame_with_visible_palette_variation(self):
        pixels = bytes(index % 16 for index in range(PIXEL_COUNT))
        unique_colors, varied_fraction = validate_screen_content(pixels)
        self.assertEqual(16, unique_colors)
        self.assertGreaterEqual(varied_fraction, 0.02)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--port", default=os.environ.get("DOOM_UART_PORT", "/dev/ttyACM0"),
                        help="KitProg UART device (default: $DOOM_UART_PORT or /dev/ttyACM0)")
    parser.add_argument(
        "--output",
        type=Path,
        default=ROOT / "build" / "framebuffer.png",
        help="destination color PNG path",
    )
    parser.add_argument("--raw", type=Path, help="raw indexed dump path")
    parser.add_argument("--timeout", type=float, default=15.0,
                        help="UART capture timeout (maximum 60 seconds)")
    parser.add_argument("--unit", action="store_true",
                        help="run screen-content tests without hardware")
    args = parser.parse_args()

    if args.unit:
        result = unittest.TextTestRunner(verbosity=2).run(
            unittest.defaultTestLoader.loadTestsFromTestCase(FramebufferTests)
        )
        return 0 if result.wasSuccessful() else 1
    if args.timeout <= 0 or args.timeout > 60:
        parser.error("--timeout must be positive and no more than 60 seconds")

    output = args.output.resolve()
    raw_output = args.raw.resolve() if args.raw else output.with_suffix(".raw")
    capture_framebuffer(args.port, output, raw_output, args.timeout)
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
