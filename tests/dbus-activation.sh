#!/usr/bin/env bash
set -euo pipefail

# Use the installed activation file, with preview enabled on this private bus.
fixture=$(mktemp -d)
trap 'rm -rf -- "$fixture"' EXIT
cmake --install "$1" --prefix "$fixture" >/dev/null
name=io.github.plasmashutdownui.Dialog
export XDG_DATA_HOME="$fixture/share" XDG_RUNTIME_DIR="$fixture/runtime"
mkdir -m 700 "$XDG_RUNTIME_DIR"
service="$XDG_DATA_HOME/dbus-1/services/$name.service"
grep -q -- ' --dbus$' "$service"
sed -i 's/ --dbus$/ --dbus --preview -platform offscreen/' "$service"

dbus-run-session -- bash -eu -o pipefail -s -- "$name" <<'PRIVATE_BUS'
name=$1
owner_pid() {
    busctl --user call org.freedesktop.DBus /org/freedesktop/DBus org.freedesktop.DBus GetConnectionUnixProcessID s "$name"
}
close_preview() {
    if pid=$(owner_pid 2>/dev/null); then kill "${pid#u }"; fi
}
trap close_preview EXIT
busctl --user call "$name" /Dialog "$name" Show
original=$(owner_pid)
busctl --user introspect "$name" /Dialog "$name" | grep -Eq '^\.Show +method +- +-'
busctl --user call "$name" /Dialog "$name" Show
[[ "$(owner_pid)" == "$original" ]]
PRIVATE_BUS
