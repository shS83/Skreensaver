#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
bash build-any.sh
mkdir -p captures
for palette in violet aurora solar; do
  id=true_raytrace_$palette
  ./any-scene . true_raytrace --scheme "$id" --demo --frames 12 --snapshot 2>&1 | tee "captures/$id.log"
  grep -q '12 frames, 0 warnings' "captures/$id.log"
  mv captures/true_raytrace.ppm "captures/$id.ppm"
done
