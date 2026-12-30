#!/bin/bash
set -eu
here=$(cd "$(dirname "$0")" && pwd)
root=$(cd "$here/../.." && pwd)
r5=${R5_ROOT:-"$root/local-r5"}
scene="$r5/scenes/bin/oscilloscope.pur3s"
printf '[launcher] First Light 0.0.22   R5_ROOT=%s\n' "$r5" >&2
for file in "$here"/*.hpp "$here/Pur3VM.cpp" "$here/build-first-light.sh"; do
    if [[ ! -x "$here/first-light" || "$file" -nt "$here/first-light" ]]; then
        bash "$here/build-first-light.sh"
        break
    fi
done
args=()
if [[ ${FIRST_LIGHT_ORIGINAL_PRESETS:-1} == 1 ]]; then
    python3 "$here/preset-index.py" "$r5" "$here/presets.tsv"
    args+=(--preset-index "$here/presets.tsv")
fi
if [[ -f "$r5/shaders/vSimple.glsl" && ${FIRST_LIGHT_BUILTIN:-0} != 1 ]]; then
    args+=(--shaders "$r5/shaders")
fi
printf '[launcher] starting %s\n' "$here/first-light" >&2
rc=0
"$here/first-light" "$scene" "${args[@]}" "$@" || rc=$?
printf '[launcher] exit=%d\n' "$rc" >&2
exit "$rc"
