#!/usr/bin/env bash
# case.sh <shell|mutter> <name> <program> <seconds> [NAME=value ...]: one run in a session of its own (dbus-run-session bash case.sh ...)
COMP="$1"; NAME="$2"; PROG="$3"; SECS="$4"; shift 4
HERE="$(cd "$(dirname "$0")" && pwd)"; O="$W216_OUT/$COMP-$NAME"; rm -rf "$O"; mkdir -p "$O"
export XDG_RUNTIME_DIR="$O/run" HOME="$O/home" XDG_CURRENT_DESKTOP=GNOME XDG_SESSION_TYPE=wayland LIBGL_ALWAYS_SOFTWARE=1 GIO_USE_VFS=local
mkdir -p "$XDG_RUNTIME_DIR" "$HOME"; chmod 700 "$XDG_RUNTIME_DIR"
export MUTTER_DEBUG="${MUTTER_DEBUG_WANTED:-ping,window-state}"
MON=(); for m in ${W216_MON:-1280x720@60}; do MON+=(--virtual-monitor "$m"); done
if [ "$COMP" = shell ]; then
    gsettings set org.gnome.desktop.interface enable-hot-corners false
    gsettings set org.gnome.shell welcome-dialog-last-shown-version 99 2> /dev/null
    ANIM=""; gnome-shell --help 2>&1 | grep -q force-animations && ANIM=--force-animations
    gnome-shell $ANIM --headless --no-x11 "${MON[@]}" --wayland-display=w216 --unsafe-mode > "$O/comp.txt" 2>&1 &
else
    mutter --headless --no-x11 "${MON[@]}" --wayland-display=w216 > "$O/comp.txt" 2>&1 &
fi
CP=$!
if [ -n "${W216_PW:-}" ]; then          # a sound server with a device that swallows everything
    pipewire > "$O/pw.txt" 2>&1 & sleep 0.5; wireplumber >> "$O/pw.txt" 2>&1 & sleep 1
    pw-cli create-node adapter '{ factory.name=support.null-audio-sink node.name=nothing media.class=Audio/Sink object.linger=true audio.position=[FL FR] }' >> "$O/pw.txt" 2>&1
    AUDIO=pipewire
fi
for i in $(seq 1 60); do [ -S "$XDG_RUNTIME_DIR/w216" ] && break; kill -0 $CP 2> /dev/null || break; sleep 0.5; done
[ -S "$XDG_RUNTIME_DIR/w216" ] || { echo "== $COMP $NAME: no compositor"; tail -n 25 "$O/comp.txt"; exit 1; }
sleep 2
if [ -n "${W216_SCALE:-}" ]; then gdctl set --logical-monitor --primary --monitor Meta-0 --scale "$W216_SCALE" > "$O/scale.txt" 2>&1; gdctl show >> "$O/scale.txt" 2>&1; sleep 1; fi
python3 "$HERE/drive.py" "$((SECS + 1))" "$O" "$COMP" > "$O/eye.txt" 2>&1 &
EP=$!
( export WAYLAND_DISPLAY=w216 SDL_AUDIODRIVER=${AUDIO:-dummy} PS3RECOMP_VK_WINDOW=1 PS3RECOMP_VK_FULLSCREEN=1 PS3RECOMP_VK_GUEST_PROGRAMS=1 VK_DRAW_BATCH=1 \
         PS3RECOMP_VK_NO_READBACK=1 PS3RECOMP_VK_ASYNC_SHADERS=1 VK_RB_ASYNC=1 GCM_DRAIN_STAT=1 "$@"
  [ -n "${W216_SDL:-}" ] && export LD_LIBRARY_PATH="$W216_SDL" SDL_VIDEODRIVER=wayland
  unset DISPLAY LIBGL_ALWAYS_SOFTWARE MUTTER_DEBUG
  timeout -k 3 $((SECS + 25)) "$PROG" "$SECS" ) > "$O/game.txt" 2>&1 &
GP=$!
sleep $((SECS - 1))     # where every thread is, a second before the end
P="$(pgrep -n -x "$(basename "$PROG")")"
[ -n "$P" ] && timeout 40 gdb -p "$P" -batch -nx -ex "set pagination off" -ex "set debuginfod enabled off" -ex "thread apply all bt 14" > "$O/stacks.txt" 2>&1
wait $GP; echo "exit $?" >> "$O/game.txt"
wait $EP
kill $CP 2> /dev/null; sleep 0.5; kill -9 $CP 2> /dev/null
python3 "$HERE/read.py" "$O" "$COMP $NAME"
