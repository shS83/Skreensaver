#!/usr/bin/env bash
# Run after building, without touching the logged-in user's settings or session.
set -euo pipefail
binary=$(realpath "${1:-build/skreensaver}")
version=$(cat "$(dirname "$0")/../VERSION")
[[ $(env -u DISPLAY -u WAYLAND_DISPLAY "$binary" --version) == "Skreensaver $version" ]]
tmp=$(mktemp -d)
trap 'rm -rf -- "$tmp"' EXIT
export HOME=$tmp XDG_CONFIG_HOME=$tmp/config XDG_DATA_HOME=$tmp/data XDG_CACHE_HOME=$tmp/cache
export QT_QPA_PLATFORM=offscreen XDG_CURRENT_DESKTOP=Pantheon
unset DISPLAY WAYLAND_DISPLAY
export XDG_RUNTIME_DIR="$tmp/run"
mkdir -m 700 "$XDG_RUNTIME_DIR"
dbus-run-session -- bash -eu -c '
    binary=$1
    "$binary" --background &
    owner=$!
    separate=
    cleanup() {
        kill "$owner" ${separate:+"$separate"} 2>/dev/null || true
        wait || true
    }
    trap cleanup EXIT
    for i in {1..100}; do
        if gdbus introspect --session --dest fi.musik.Skreensaver --object-path /Settings 2>/dev/null | grep -q Present; then
            break
        fi
        sleep 0.1
    done
    kill -0 "$owner"
    timeout 10 "$binary" --dark
    DBUS_SESSION_BUS_ADDRESS=unix:path="$HOME/missing" "$binary" --standalone --dark &
    separate=$!
    sleep 2
    kill -0 "$separate"
    kill -0 "$owner"
    "$binary" --standalone --background && exit 1 || [[ $? == 2 ]]
' _ "$binary"
echo "Skreensaver $version startup checks passed"
