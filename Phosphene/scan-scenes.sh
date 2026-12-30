#!/bin/bash
set -eu
here=$(cd "$(dirname "$0")" && pwd)
root=$(cd "$here/../.." && pwd)
"${CXX:-g++}" -std=c++20 -O2 -Wall -Wextra "$here/SceneScan.cpp" -o "$here/scene-scan"
exec "$here/scene-scan" "${1:-${R5_ROOT:-$root/local-r5}/scenes/bin}"
