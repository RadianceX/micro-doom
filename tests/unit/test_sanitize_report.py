# Copyright (C) 2026 RadianceX
# SPDX-License-Identifier: GPL-2.0-or-later
"""Tests for sanitize_report.py."""

import unittest

import sanitize_report

REPO = "/work/micro-doom"

LOG = f"""\
{REPO}/engine/src/doom/r_main.c:949:36: runtime error: left shift of negative value -92
{REPO}/engine/src/doom/r_main.c:949:36: runtime error: left shift of negative value -12
{REPO}/engine/src/doom/p_mobj.c:935:40: runtime error: signed integer overflow: 4 * 536870912 cannot be represented in type 'int'
=================================================================
==1==ERROR: AddressSanitizer: global-buffer-overflow on address 0x1 at pc 0x2
SUMMARY: AddressSanitizer: global-buffer-overflow {REPO}/engine/src/pd_render.cpp:1435 in draw_visplanes
{REPO}/engine/platform/video.c:12:3: runtime error: load of misaligned address 0x1 for type 'int'
"""


class ParseTests(unittest.TestCase):
    def test_runtime_errors_are_grouped_by_file_line_and_kind(self):
        findings = sanitize_report.parse(LOG, REPO)
        keys = {(f.path, f.line, f.kind) for f in findings}
        self.assertIn(("engine/src/doom/r_main.c", 949, "left shift of negative value"), keys)
        self.assertIn(("engine/src/doom/p_mobj.c", 935, "signed integer overflow"), keys)
        self.assertEqual(sum(1 for f in findings if f.path.endswith("r_main.c")), 1)

    def test_address_sanitizer_summaries_are_findings(self):
        findings = sanitize_report.parse(LOG, REPO)
        asan = [f for f in findings if f.kind.startswith("AddressSanitizer")]
        self.assertEqual(len(asan), 1)
        self.assertEqual(asan[0].path, "engine/src/pd_render.cpp")
        self.assertEqual(asan[0].line, 1435)
        self.assertIn("global-buffer-overflow", asan[0].kind)


class InterceptorTests(unittest.TestCase):
    def test_a_report_that_starts_in_libc_is_attributed_to_our_code_frame(self):
        log = (
            "==1==ERROR: AddressSanitizer: heap-buffer-overflow on address 0x1 at pc 0x2\n"
            "    #0 0x1 in __interceptor_memcpy (libasan.so+0x1)\n"
            f"    #1 0x2 in draw {REPO}/engine/platform/video.c:77:9\n"
            f"    #2 0x3 in I_FinishUpdate {REPO}/engine/src/doom/d_main.c:5:1\n"
            "SUMMARY: AddressSanitizer: heap-buffer-overflow (libasan.so+0x1) in __interceptor_memcpy\n"
        )
        findings = sanitize_report.parse(log, REPO)
        self.assertEqual([(f.path, f.line) for f in findings], [("engine/platform/video.c", 77)])
        self.assertEqual(len(sanitize_report.gating(findings)), 1)

    def test_a_report_without_any_repo_frame_is_still_listed(self):
        log = (
            "==1==ERROR: AddressSanitizer: allocation-size-too-big on address 0x1\n"
            "    #0 0x1 in realloc (libasan.so+0x1)\n"
            "SUMMARY: AddressSanitizer: allocation-size-too-big (libasan.so+0x1) in realloc\n"
        )
        findings = sanitize_report.parse(log, REPO)
        self.assertEqual(len(findings), 1)
        self.assertTrue(findings[0].kind.startswith("AddressSanitizer"))


class GateTests(unittest.TestCase):
    def test_only_findings_in_our_own_code_gate(self):
        findings = sanitize_report.parse(LOG, REPO)
        gating = sanitize_report.gating(findings)
        self.assertEqual([f.path for f in gating], ["engine/platform/video.c"])

    def test_board_port_findings_gate_too(self):
        log = f"{REPO}/doom-062/source/display.c:5:1: runtime error: shift exponent 40 is too large\n"
        gating = sanitize_report.gating(sanitize_report.parse(log, REPO))
        self.assertEqual(len(gating), 1)

    def test_engine_src_alone_does_not_gate(self):
        log = f"{REPO}/engine/src/doom/r_main.c:1:1: runtime error: left shift of negative value -1\n"
        self.assertEqual(sanitize_report.gating(sanitize_report.parse(log, REPO)), [])


if __name__ == "__main__":
    unittest.main()
