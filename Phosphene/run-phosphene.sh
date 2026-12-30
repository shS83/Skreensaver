#!/usr/bin/env bash
set -eu
cd "$(dirname "$0")"
case ${1:-} in
 --r4|--liquid) mode=$1; shift ;;
 --rotation) shift; exec bash run-rotation.sh "$@" ;;
 *) exec bash run-rotation.sh "$@" ;;
esac
for src in *.hpp Pur3VM.cpp build-any.sh; do
 if [[ ! -x any-scene || $src -nt any-scene ]]; then
  bash build-any.sh
  break
 fi
done
if [[ $mode == --r4 ]]; then
 exec ./any-scene . --playlist R4.tsv --cycle --seconds "${ROTATION_SECONDS:-30}" "$@"
fi
exec ./any-scene . liquid_genesis "$@"
