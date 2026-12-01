#!/usr/bin/env python3
# Copyright (C) 2026 RadianceX
# SPDX-License-Identifier: GPL-2.0-or-later
"""Summarise the AddressSanitizer and UBSan output of a `make sanitize` run.

Findings in engine/src (Doom's own code) are listed for the cleanup but do not fail the run;
findings in engine/platform and doom-062/source, or a failed test, do.

Usage: sanitize_report.py --log FILE --repo DIR [--status N]
"""

import argparse
import collections
import re
import sys

Finding = collections.namedtuple("Finding", "path line kind")

UBSAN = re.compile(r"^(?P<path>/\S+?):(?P<line>\d+):\d+: runtime error: (?P<message>.*)$")
ASAN = re.compile(r"^SUMMARY: AddressSanitizer: (?P<kind>\S+) (?P<path>/\S+?):(?P<line>\d+)")
ASAN_ANY = re.compile(r"^SUMMARY: AddressSanitizer: (?P<kind>\S+)")
ASAN_START = re.compile(r"^==\d+==ERROR: AddressSanitizer")
FRAME = re.compile(r"^\s+#\d+ 0x[0-9a-f]+ in \S+ (?P<path>/\S+?):(?P<line>\d+)")
OWN_CODE = ("engine/platform/", "doom-062/source/")


def _kind(message):
    """The message without its numbers: 'left shift of negative value -92' -> '... value'."""
    words = []
    for word in message.split():
        if re.fullmatch(r"-?\d+|0x[0-9a-f]+", word):
            break
        words.append(word)
    return " ".join(words).rstrip(":")


def parse(log, repo):
    """Return the distinct findings of a log, one per (file, line, kind)."""
    prefix = repo.rstrip("/") + "/"
    seen = collections.OrderedDict()
    frames = []  # (path, line) of the stack frames of the AddressSanitizer report in progress
    for line in log.splitlines():
        if ASAN_START.match(line):
            frames = []
            continue
        frame = FRAME.match(line)
        if frame:
            frames.append((frame["path"].replace(prefix, ""), int(frame["line"])))
            continue
        any_summary = ASAN_ANY.match(line)
        if any_summary:
            # The top frame can be a libc interceptor; blame our own code if it is in the stack.
            own = [f for f in frames if f[0].startswith(OWN_CODE)]
            where = own[0] if own else (frames[0] if frames else None)
            summary = ASAN.match(line)
            if where is None and summary:
                where = (summary["path"].replace(prefix, ""), int(summary["line"]))
            path, number = where if where else ("(libc)", 0)
            seen[Finding(path, number, "AddressSanitizer " + any_summary["kind"])] = True
            frames = []
            continue
        found = UBSAN.match(line)
        if found:
            key = Finding(found["path"].replace(prefix, ""), int(found["line"]), _kind(found["message"]))
            seen[key] = True
            continue
    return list(seen)


def gating(findings):
    """The findings that fail the run: those in the platform glue and the board port."""
    return [f for f in findings if f.path.startswith(OWN_CODE)]


def main(argv=None):
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--log", required=True)
    parser.add_argument("--repo", required=True)
    parser.add_argument("--status", type=int, default=0, help="exit status of the test run")
    args = parser.parse_args(argv)

    with open(args.log, errors="replace") as handle:
        log = handle.read()
    findings = parse(log, args.repo)
    by_file = collections.Counter(f.path for f in findings)
    print(f"{len(findings)} distinct sanitizer finding(s) in {len(by_file)} file(s):")
    for path, count in sorted(by_file.items()):
        print(f"  {count:4d}  {path}")
    for finding in findings:
        if finding.kind.startswith("AddressSanitizer"):
            print(f"  ASAN {finding.path}:{finding.line}: {finding.kind}")
    failed = gating(findings)
    for finding in failed:
        print(f"FAIL: {finding.path}:{finding.line}: {finding.kind}")
    if args.status != 0:
        print(f"FAIL: the tests ended with status {args.status}")
    return 1 if (failed or args.status != 0) else 0


if __name__ == "__main__":
    sys.exit(main())
