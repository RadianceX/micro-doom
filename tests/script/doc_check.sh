#!/bin/sh
# Copyright (C) 2026 RadianceX
# SPDX-License-Identifier: GPL-2.0-or-later
# Check the Doxygen comments of the engine files listed in tests/script/engine_format_files.txt with
# `clang -Wdocumentation` (host build flags, as the unit tests use them). Prints nothing when clean.
set -e
ROOT=$(cd "$(dirname "$0")/../.." && pwd)
cd "$ROOT"
FLAGS=$(make -s -f - flags <<MK
REPO := $ROOT
include tests/unit/sources.mk
flags:
	@echo \$(addprefix -I,\$(ENGINE_FW_INCLUDES)) \$(addprefix -D,\$(ENGINE_FW_DEFINES))
MK
)
STATUS=0
for f in $(grep -E '\.(c|cpp)$' tests/script/engine_format_files.txt); do
    case "$f" in *.cpp) STD="-x c++ -std=gnu++17" ;; *) STD="-std=gnu11" ;; esac
    # shellcheck disable=SC2086
    ${CLANG:-clang-18} -fsyntax-only -funsigned-char -include tests/unit/host/host_compat.h -Itests/unit/host \
        -Iengine/platform $FLAGS -DNDEBUG -DHOST_REPO_ROOT='"."' -Wdocumentation -Wno-everything \
        -Wdocumentation $STD "$f" 2>&1 | grep -E "warning:|error:" || true
done
