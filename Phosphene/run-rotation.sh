#!/usr/bin/env bash
set -eu
here=$(cd "$(dirname "$0")" && pwd)
cd "$here"
r5=${R5_ROOT:-}
if [[ -z "$r5" ]]; then
 for candidate in "$here/local-r5" "$here/../local-r5" "$here/../../local-r5"; do
  if [[ -d "$candidate/scenes/bin" ]]; then r5=$candidate; break; fi
 done
elif [[ ! -d "$r5/scenes/bin" ]]; then
 echo "R5_ROOT does not contain scenes/bin: $r5" >&2
 exit 1
fi
for src in *.hpp Pur3VM.cpp build-any.sh; do
 if [[ ! -x any-scene || $src -nt any-scene ]]; then
  bash build-any.sh
  break
 fi
done
playlist=$(mktemp)
trap 'rm -f -- "$playlist"' EXIT
if [[ -z "$r5" ]]; then
 echo 'local-r5 missing. Playing Liquid Genesis, True Raytrace and R4. Set R5_ROOT for the full rotation.' >&2
 printf 'liquid_genesis\ntrue_raytrace\ttrue_raytrace_violet\ttrue_raytrace_aurora\ttrue_raytrace_solar\n' > "$playlist"
 r5=.
else
while IFS=$'\t' read -r name scheme; do
 mapfile -t variants < <(awk -F '\t' -v s="$name" '$1==s{print $2}' meta-variants.tsv)
 if ((!${#variants[@]})) || [[ ${ALL_VARIANTS:-0} == 1 ]]; then
  mapfile -t variants < <(python3 variants.py "$r5" "$name")
 fi
 printf '%s' "$name" >> "$playlist"
 if ((${#variants[@]})); then printf '\t%s' "${variants[@]}" >> "$playlist"; else printf '\t%s' "$scheme" >> "$playlist"; fi
 printf '\n' >> "$playlist"
done < <(awk -F '\t' '$3=="VISIBLE"{print $1 "\t" $2}' visual-results.tsv)
fi
cat R4.tsv >> "$playlist"
echo "[Phosphene] $(wc -l < "$playlist") scenes, ${ROTATION_SECONDS:-30} s" >&2
./any-scene "$r5" --playlist "$playlist" --cycle --seconds "${ROTATION_SECONDS:-30}" "$@"
