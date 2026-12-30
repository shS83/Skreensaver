#!/bin/sh
set -eu
cd "$(dirname "$0")"
"${CXX:-g++}" -std=c++20 -O2 -DPUR3_GL -DFIRST_LIGHT -DANY_SCENE Pur3VM.cpp -o any-scene -l:libSDL2-2.0.so.0 -l:libEGL.so.1 -l:libGL.so.1 -ldl
