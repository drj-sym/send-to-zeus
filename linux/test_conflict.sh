#!/bin/bash
# SPDX-License-Identifier: CC0-1.0
# Build the actual dialog in isolation: no host, transfers or FTP client linked.
set -euo pipefail
here=$(cd -- "$(dirname -- "$0")" && pwd)
work=$(mktemp -d)
trap 'rm -rf -- "$work"' EXIT
python3 - "$here/../src/plugin.cpp" "$work/dialog.inc" <<'PY'
from pathlib import Path
import sys

source = Path(sys.argv[1]).read_text(encoding="utf-8")
def block(start, end):
    pos = source.index(start)
    return source[pos:source.index(end, pos)]
Path(sys.argv[2]).write_text(
    block("wxString ui(", "std::string bytes(") +
    block("struct Target {", "void notify(") +
    block("bool confirm(", "// Keep the destructive choice") +
    block("zeus::Conflict chooseConflict(", "// Keep wx objects"), encoding="utf-8")
PY
read -r -a wxflags <<<"$(wx-config --cxxflags)"
read -r -a wxlibs <<<"$(wx-config --libs)"
g++ -std=c++17 -Wall -Wextra -I"$work" -I"$here/../src" "${wxflags[@]}" \
    "$here/test_conflict.cpp" "${wxlibs[@]}" -o "$work/test"
HOME="$work" XDG_CONFIG_HOME="$work" GDK_BACKEND=x11 timeout 25 xvfb-run -a "$work/test"
