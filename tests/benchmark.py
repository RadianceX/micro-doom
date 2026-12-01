#!/usr/bin/env python3
# Copyright (C) 2026 RadianceX
# SPDX-License-Identifier: GPL-2.0-or-later
"""Run the on-board timedemo benchmark over UART and check a dumped frame."""

import argparse
import hashlib
import os
import re
import sys
import time
import unittest

from pathlib import Path

from dump_framebuffer import UARTReader, open_uart, write_indexed_png, write_request


VIEW_WIDTH = 320
VIEW_HEIGHT = 216  # a level frame: 184 view rows and the 32-row status bar
PANEL_ROWS = 240
PALETTE_SIZE = 256 * 3
READBACK_TOLERANCE = 4  # TFT_PIXEL_TOLERANCE in display.c

RESULT_RE = re.compile(r"TIMEDEMO RESULT gametics=(\d+) ms=(\d+) fps_x100=(\d+)")
PERF_RE = re.compile(
    r"PERF frames=(\d+) frame_us=(\d+) tics_us=(\d+) render_us=(\d+) "
    r"present_us=(\d+) other_us=(\d+)"
)
FRAMEBUFFER_RE = re.compile(rb"FRAMEBUFFER (\d+) (\d+) (\d+) (\d+)\r\n")
READBACK_RE = re.compile(rb"READBACK (\d+) (\d+) (\d+)\r\n")


def parse_result(text):
    """Return the TIMEDEMO RESULT and PERF fields of a transcript as ints."""
    result = RESULT_RE.search(text)
    perf = PERF_RE.search(text)
    if result is None or perf is None:
        raise ValueError("transcript has no complete TIMEDEMO RESULT and PERF lines")
    keys = ("gametics", "ms", "fps_x100", "frames", "frame_us", "tics_us", "render_us",
            "present_us", "other_us")
    return dict(zip(keys, map(int, result.groups() + perf.groups())))


def frame_digest(pixels, palette):
    return hashlib.sha256(pixels + palette).hexdigest()


def readback_mismatches(pixels, palette, readback, width=VIEW_WIDTH, height=VIEW_HEIGHT,
                        panel_rows=PANEL_ROWS, tolerance=READBACK_TOLERANCE):
    """Count panel pixels that differ from the indexed frame by more than tolerance.

    The frame is centered on the panel rows; the rows above and below it must be black.
    """
    if len(readback) != width * panel_rows * 3:
        raise ValueError(f"expected {width * panel_rows * 3} readback bytes, got {len(readback)}")
    pad = (panel_rows - height) // 2
    mismatches = 0
    for row in range(panel_rows):
        y = row - pad
        for x in range(width):
            if 0 <= y < height:
                index = pixels[y * width + x]
                r, g, b = palette[3 * index : 3 * index + 3]
                expected = (r & 0xF8, g & 0xFC, b & 0xF8)
            else:
                expected = (0, 0, 0)
            offset = (row * width + x) * 3
            actual = readback[offset : offset + 3]
            if any(abs(a - e) > tolerance for a, e in zip(actual, expected)):
                mismatches += 1
    return mismatches


def parse_capture(data, dump):
    """Split a benchmark transcript into (result, frame).

    frame is (pixels, palette, readback) when dump is set, otherwise None.
    """
    result_at = data.find(b"TIMEDEMO RESULT")
    if result_at < 0:
        raise ValueError("transcript has no TIMEDEMO RESULT line")
    frame = None
    if dump:
        header = FRAMEBUFFER_RE.search(data, 0, result_at)
        if header is None:
            raise ValueError("dump tic not reached: no FRAMEBUFFER block before the result")
        width, height, pixel_count, palette_size = map(int, header.groups())
        start = header.end()
        pixels = data[start : start + pixel_count]
        palette = data[start + pixel_count : start + pixel_count + palette_size]
        readback_header = READBACK_RE.search(data, start + pixel_count + palette_size, result_at)
        if readback_header is None:
            raise ValueError("FRAMEBUFFER block has no READBACK block after it")
        _, _, readback_size = map(int, readback_header.groups())
        readback = data[readback_header.end() : readback_header.end() + readback_size]
        if len(pixels) != width * height or len(readback) != readback_size:
            raise ValueError("truncated frame dump")
        frame = (pixels, palette, readback)
    return parse_result(data[result_at:].decode("latin-1")), frame


def check_same_demo(results):
    """Raise ValueError unless every run played the same number of demo tics."""
    lengths = sorted({result["gametics"] for result in results})
    if len(lengths) > 1:
        raise ValueError(f"runs played different demo lengths: {lengths} gametics")


def check_same_frame(digests):
    """Raise ValueError unless every run dumped the same frame."""
    if len(set(digests)) > 1:
        raise ValueError(f"runs dumped different frames: {sorted(set(digests))}")


def run_benchmark(device, dump_at, timeout):
    """Send TIMEDEMO [tic] and return parse_capture() of the board's answer."""
    deadline = time.monotonic() + timeout
    fd = open_uart(device)
    try:
        reader = UARTReader(fd)
        command = b"TIMEDEMO\n" if dump_at is None else f"TIMEDEMO {dump_at}\n".encode()
        write_request(fd, command, deadline)
        while True:
            perf_at = reader.pending.find(b"\nPERF ")
            if perf_at >= 0 and reader.pending.find(b"\r\n", perf_at + 1) >= 0:
                break
            error_at = reader.pending.find(b"UART CONTROL ERROR")
            if error_at >= 0:
                line = bytes(reader.pending[error_at:]).split(b"\r\n", 1)[0]
                raise RuntimeError(line.decode("latin-1"))
            reader._receive(deadline)
        data = bytes(reader.pending)
    finally:
        os.close(fd)
    return parse_capture(data, dump_at is not None)


def build_parser():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--port", default=os.environ.get("DOOM_UART_PORT", "/dev/ttyACM0"),
                        help="KitProg UART device (default: $DOOM_UART_PORT or /dev/ttyACM0)")
    parser.add_argument("--runs", type=int, default=1, help="number of benchmark runs")
    parser.add_argument("--dump-at", type=int, metavar="TIC",
                        help="dump the frame at this demo tic and check the panel readback")
    parser.add_argument("--timeout", type=float, default=900.0,
                        help="seconds to wait for each run's result (default 900)")
    parser.add_argument("--save", type=Path, metavar="DIR",
                        help="save each dumped frame as DIR/run<N>.png and run<N>.raw")
    return parser


def main():
    args = build_parser().parse_args()

    failed = False
    fps = []
    results = []
    digests = []
    for run in range(1, args.runs + 1):
        try:
            result, frame = run_benchmark(args.port, args.dump_at, args.timeout)
        except TimeoutError:
            print(f"run {run}: FAIL: no TIMEDEMO RESULT within {args.timeout:g} s")
            return 1
        except (OSError, RuntimeError, ValueError) as error:
            print(f"run {run}: FAIL: {error}")
            return 1
        fps.append(result["fps_x100"] / 100)
        results.append(result)
        print(
            f"run {run}: fps={result['fps_x100'] / 100:.2f} gametics={result['gametics']} "
            f"ms={result['ms']} frame_us={result['frame_us']} tics_us={result['tics_us']} "
            f"render_us={result['render_us']} present_us={result['present_us']} "
            f"other_us={result['other_us']}"
        )
        if frame is not None:
            pixels, palette, readback = frame
            mismatches = readback_mismatches(pixels, palette, readback,
                                             height=len(pixels) // VIEW_WIDTH)
            digests.append(frame_digest(pixels, palette))
            print(f"digest={digests[-1]} readback_mismatches={mismatches}")
            if args.save is not None:
                args.save.mkdir(parents=True, exist_ok=True)
                (args.save / f"run{run}.raw").write_bytes(pixels + palette)
                write_indexed_png(args.save / f"run{run}.png", pixels, palette)
            failed = failed or mismatches != 0
    print(f"mean_fps={sum(fps) / len(fps):.2f} over {len(fps)} run(s)")
    try:
        check_same_demo(results)
        check_same_frame(digests)
    except ValueError as error:
        print(f"FAIL: {error}")
        failed = True
    return 1 if failed else 0


def _result_text(gametics=2134, ms=61000, fps_x100=3498):
    return (
        f"TIMEDEMO RESULT gametics={gametics} ms={ms} fps_x100={fps_x100}\r\n"
        "PERF frames=2134 frame_us=28585 tics_us=3000 render_us=15000 "
        "present_us=10000 other_us=585\r\n"
    )


def _synthetic_frame(width=4, height=2, panel_rows=6):
    pixels = bytes(i % 256 for i in range(width * height))
    palette = bytearray(256 * 3)
    for i in range(256):
        palette[3 * i : 3 * i + 3] = bytes((i, 255 - i, (i * 7) % 256))
    pad = (panel_rows - height) // 2
    readback = bytearray(width * panel_rows * 3)
    for y in range(height):
        for x in range(width):
            index = pixels[y * width + x]
            r, g, b = palette[3 * index : 3 * index + 3]
            offset = ((y + pad) * width + x) * 3
            # The panel returns 6-bit channels: allow up to 4 off the RGB565 value.
            readback[offset : offset + 3] = bytes(((r & 0xF8) + 4, (g & 0xFC) + 3, (b & 0xF8) + 4))
    return pixels, bytes(palette), readback


class BenchmarkTests(unittest.TestCase):
    def test_parses_result_and_breakdown(self):
        self.assertEqual(
            {
                "gametics": 2134,
                "ms": 61000,
                "fps_x100": 3498,
                "frames": 2134,
                "frame_us": 28585,
                "tics_us": 3000,
                "render_us": 15000,
                "present_us": 10000,
                "other_us": 585,
            },
            parse_result("noise\r\n" + _result_text()),
        )

    def test_missing_result_raises(self):
        with self.assertRaises(ValueError):
            parse_result(_result_text().split("\r\n", 1)[1])

    def test_digest_is_stable(self):
        pixels, palette, _ = _synthetic_frame()
        self.assertEqual(frame_digest(pixels, palette), frame_digest(pixels, palette))
        changed = bytes((pixels[0] ^ 1,)) + pixels[1:]
        self.assertNotEqual(frame_digest(pixels, palette), frame_digest(changed, palette))

    def test_matching_readback_has_no_mismatches(self):
        pixels, palette, readback = _synthetic_frame()
        self.assertEqual(
            0, readback_mismatches(pixels, palette, bytes(readback), 4, 2, 6)
        )

    def test_padding_rows_must_be_black(self):
        pixels, palette, readback = _synthetic_frame()
        readback[0] = 0x10
        self.assertEqual(
            1, readback_mismatches(pixels, palette, bytes(readback), 4, 2, 6)
        )

    def test_runs_of_different_demos_are_rejected(self):
        with self.assertRaisesRegex(ValueError, "different demo lengths"):
            check_same_demo([{"gametics": 5026}, {"gametics": 3836}])
        check_same_demo([{"gametics": 5026}, {"gametics": 5026}])

    def test_runs_with_different_frames_are_rejected(self):
        with self.assertRaisesRegex(ValueError, "different frames"):
            check_same_frame(["aa", "bb"])
        check_same_frame(["aa", "aa"])
        check_same_frame([])

    def test_default_timeout_covers_a_baseline_run(self):
        # One baseline run of demo1 takes about 490 s, a dump run a little longer.
        self.assertGreaterEqual(build_parser().parse_args([]).timeout, 900)

    def test_missing_dump_is_reported(self):
        with self.assertRaisesRegex(ValueError, "dump tic not reached"):
            parse_capture(_result_text().encode(), dump=True)

    def test_capture_extracts_frame_and_readback(self):
        pixels, palette, readback = _synthetic_frame(320, 216, 240)
        data = (
            b"FRAMEBUFFER 320 216 69120 768\r\n" + pixels + palette + b"\r\nFRAMEBUFFER_END\r\n"
            + b"READBACK 320 240 230400\r\n" + bytes(readback) + b"\r\nREADBACK_END\r\n"
            + _result_text().encode()
        )
        result, frame = parse_capture(data, dump=True)
        self.assertEqual(3498, result["fps_x100"])
        self.assertEqual((pixels, palette, bytes(readback)), frame)


if __name__ == "__main__":
    sys.exit(main())
