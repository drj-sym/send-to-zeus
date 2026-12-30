#!/bin/bash
# SPDX-License-Identifier: CC0-1.0
# Native build for the Debian 12 arm64 OpenCPN Plugin Manager.
set -euo pipefail
export LC_ALL=C
here=$(cd -- "$(dirname -- "$0")" && pwd)
src="$here/../src"
include=${OCPN_INCLUDE:-"$HOME/OpenCPN-5.14/include"}
host=${OCPN_BINARY:-/usr/local/bin/opencpn}
out=${1:-"$PWD"}
if [[ $(dpkg --print-architecture) != arm64 || $(uname -m) != aarch64 ]] ||
   ! grep -Eq '^VERSION_ID="?12"?$' /etc/os-release; then
    echo "Requires Debian 12 arm64." >&2
    exit 1
fi
[[ -r "$include/ocpn_plugin.h" && -x "$host" && -d "$out" ]] ||
    { echo "Check OCPN_INCLUDE, OCPN_BINARY and output directory." >&2; exit 1; }
work=$(mktemp -d)
trap 'rm -rf -- "$work"' EXIT
so="$work/libsendtozeus_pi.so"
read -r -a wxflags <<<"$(wx-config --cxxflags)"
read -r -a wxlibs <<<"$(wx-config --libs std,aui)"
read -r -a curlflags <<<"$(pkg-config --cflags libcurl)"
read -r -a curllibs <<<"$(pkg-config --libs libcurl)"
g++ -std=c++17 -O2 -Wall -Wextra -fPIC -shared -pthread \
    -Wl,-z,relro,-z,now -Wl,--as-needed -I"$include" \
    "${wxflags[@]}" "${curlflags[@]}" "$src/plugin.cpp" "$src/transfer.cpp" \
    "${wxlibs[@]}" "${curllibs[@]}" -o "$so"
python3 -B "$here/package.py" "$host" "$so" "$out"
