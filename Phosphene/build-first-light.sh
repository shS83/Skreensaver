#!/bin/sh
set -eu
cd "$(dirname "$0")"
echo "[build] Compiling first-light..." >&2
"${CXX:-g++}" -std=c++20 -O3 -Wall -Wextra -DPUR3_GL -DFIRST_LIGHT Pur3VM.cpp -o first-light -l:libSDL2-2.0.so.0 -l:libEGL.so.1 -l:libGL.so.1 -ldl
echo "[build] Ready. Start with bash run-first-light.sh --tunnel" >&2
