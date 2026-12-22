#!/usr/bin/env bash
# Steam Deck: a fixed graphics clock while the game runs (GT5_DECK_GPU_CLOCK, MHz; play.sh starts this next to the game).
#   deck_gpu.sh <MHz> <process id of the game>
# On Auto the Deck's graphics chip can stay at 200 MHz during a race, because the game keeps the processor far busier than
# the graphics chip: AlexWooz read 14.0 frames a second that way and 17.6 at a fixed 1100 MHz (GitHub #44). This is what
# Quick Access > Performance > Manual GPU Clock does, through SteamOS' own command (steamosctl), as the user, no password.
#   - Only when the clock is on Auto. A clock or level somebody set stays.
#   - When the game has ended, however it ended, it goes back to Auto, unless somebody changed it meanwhile.
#   - Steam sets its own values when a game comes to the front: after half a minute it looks once more.
mhz="${1:-0}" pid="${2:-0}"
say() { echo "[deck-gpu] $*" >&2; }
case "$mhz" in ''|*[!0-9]*) say "GT5_DECK_GPU_CLOCK=$mhz is not a number of MHz: left alone"; exit 0;; esac
[ "$mhz" -gt 0 ] || exit 0
host="${GT5_DECK_HOST:-/run/host}"               # the Deck's own system, seen from inside a distrobox
dmi="${GT5_DECK_DMI:-/sys/devices/virtual/dmi/id/product_name}"
case "$(cat "$dmi" 2> /dev/null)" in Jupiter|Galileo) ;; *) say "not a Steam Deck: graphics clock left alone"; exit 0;; esac
if command -v steamosctl > /dev/null 2>&1; then
    ctl() { timeout 5 steamosctl "$@" 2> /dev/null; }
elif [ -x "$host/usr/bin/steamosctl" ]; then
    # with the Deck's own C library: the box's can be older than the command needs
    ctl() { timeout 5 "$host/usr/lib/ld-linux-x86-64.so.2" --library-path "$host/usr/lib" "$host/usr/bin/steamosctl" "$@" 2> /dev/null; }
else
    say "no steamosctl here: graphics clock left alone (Quick Access > Performance > Manual GPU Clock sets it by hand)"; exit 0
fi
level() { ctl get-gpu-performance-level | sed -n 's/^GPU performance level: *//p' | tr 'A-Z' 'a-z'; }
clock() { ctl get-manual-gpu-clock | sed -n 's/^Manual GPU Clock: *\([0-9]*\).*/\1/p'; }
put() {
    ctl set-gpu-performance-level manual && ctl set-manual-gpu-clock "$mhz" && [ "$(level)" = manual ] && [ "$(clock)" = "$mhz" ]
}
back() { [ "$(level)" = manual ] && [ "$(clock)" = "$mhz" ] && ctl set-gpu-performance-level auto; }

was="$(level)"
if [ "$was" != auto ]; then say "graphics clock is on '${was:-unknown}', not on Auto: left alone"; exit 0; fi
trap '' HUP INT TERM                             # Steam ends the game's helpers with it; the clock still has to go back
if ! put; then
    ctl set-gpu-performance-level auto
    say "the graphics clock could not be set: left on Auto"; exit 0
fi
say "graphics clock $mhz MHz while the game runs (it was on Auto; GT5_DECK_GPU_CLOCK=0 leaves it alone)"
n=0
while kill -0 "$pid" 2> /dev/null; do
    sleep "${GT5_DECK_STEP:-2}"
    n=$((n + 1))
    if [ $n -eq 15 ] && [ "$(level)" = auto ] && put; then say "graphics clock was back on Auto: $mhz MHz again"; fi
done
if back; then say "the game has ended: graphics clock back on Auto"; else say "the game has ended: graphics clock left as it is now"; fi
exit 0
