#!/bin/sh
set -eu
cd "$(dirname "$0")"
"${CXX:-g++}" -std=c++20 -O2 -Wall -Wextra -DPUR3_GL Pur3VM.cpp -o pur3-preview -l:libEGL.so.1 -l:libGL.so.1
