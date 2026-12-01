#!/bin/sh
# Copyright (C) 2026 RadianceX
# SPDX-License-Identifier: GPL-2.0-or-later
# Format (apply) or check the engine files listed in tests/script/engine_format_files.txt: the sources the firmware
# builds and the engine headers they include. Files the firmware does not build stay as upstream.
# Usage: tests/format_engine.sh check|apply   (run from anywhere)
set -e
ROOT=$(cd "$(dirname "$0")/../.." && pwd)
cd "$ROOT"
case "$1" in
check) exec xargs clang-format --dry-run --Werror < tests/script/engine_format_files.txt ;;
apply) exec xargs clang-format -i < tests/script/engine_format_files.txt ;;
*) echo "usage: $0 check|apply" >&2; exit 2 ;;
esac
