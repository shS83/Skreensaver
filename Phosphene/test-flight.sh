#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
root=${R5_ROOT:-"$PWD/local-r5"}
[[ -d "$root/scenes/bin" ]] || root="$PWD/../../local-r5"
[[ -d "$root/scenes/bin" ]] || { echo "Set R5_ROOT to your local-r5 directory" >&2; exit 1; }
bash build-any.sh
mkdir -p captures
for name in twin_stream fire_tubes cubic_tunnel tex_tunnel biotunnel2 reflected_boid cube_field raytrace true_raytrace metaflow biotunnel3 biotunnelmix chained infectious simple_tunnel;do
 scheme=$(awk -v s="$name" '$1==s{print $2}' visual-results.tsv)
 ./any-scene "$root" "$name" --scheme "$scheme" --demo --frames 18 --snapshot 2>&1 | tee "captures/$name.log"
 grep -q '18 frames, 0 warnings' "captures/$name.log"
done
