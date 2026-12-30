#!/usr/bin/env bash
set -eu
cd "$(dirname "$0")"
[[ -x ./any-scene ]] || bash build-any.sh
failed=0
while IFS=$'\t' read -r id title;do
 echo "$id  $title"
 ./any-scene . "$id" --demo --snapshot --frames "${FRAMES:-12}" "$@" || failed=1
done < R4.tsv
exit "$failed"
