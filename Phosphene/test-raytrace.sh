#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
root=${R5_ROOT:-"$PWD/local-r5"}
[[ -d "$root/scenes/bin" ]] || root="$PWD/../../local-r5"
[[ -f "$root/scenes/raytrace.xml" ]] || { echo "Set R5_ROOT to your local-r5 directory" >&2; exit 1; }
bash build-any.sh
mapfile -t ids < <(python3 variants.py "$root" raytrace)
(( ${#ids[@]} > 0 ))
mkdir -p captures
for id in "${ids[@]}"; do
  [[ "$id" =~ ^raytrace_[a-zA-Z0-9_]+$ ]] || exit 1
  ./any-scene "$root" raytrace --scheme "$id" --demo --frames 36 --snapshot 2>&1 | tee "captures/$id.log"
  grep -q '36 frames, 0 warnings' "captures/$id.log"
  mv captures/raytrace.ppm "captures/$id.ppm"
done
