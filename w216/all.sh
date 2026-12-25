#!/usr/bin/env bash
# all.sh <shell|mutter>: every combination, one after the other, first silent, then with what goes over the wire written down
COMP="$1"; H="$(cd "$(dirname "$0")" && pwd)"; R="$PWD"; export W216_OUT="$R/out"; mkdir -p out
mkdir -p /run/dbus; dbus-uuidgen --ensure; dbus-daemon --system --fork 2> /dev/null
N="$R/b/new/win" F="$R/b/new/win_fixed" V="$R/b/old/win" S=14
one() { timeout 90 dbus-run-session -- bash "$H/case.sh" "$COMP" "$@" 2>&1 | grep -v "^dbus-daemon"; }
OFF="VK_REC=0 VK_PRESENT_NOW=0"
for loud in "" "WAYLAND_DEBUG=1"; do
    x="${loud:+-loud}"
    one "old$x" "$V" $S $loud
    one "all$x" "$N" $S PS3_ASPECT=auto $loud
    one "none$x" "$F" $S $OFF $loud
    one "shape$x" "$F" $S PS3_ASPECT=auto $OFF $loud
    one "record$x" "$F" $S $loud
    one "resizable$x" "$N" $S $OFF $loud
done
export W216_SCALE=1.3333
one "scaled-old" "$V" $S WAYLAND_DEBUG=1; cat "$W216_OUT/$COMP-scaled-old/scale.txt" | head -20
one "scaled-all" "$N" $S PS3_ASPECT=auto WAYLAND_DEBUG=1
exit 0
