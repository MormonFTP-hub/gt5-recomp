#!/usr/bin/env bash
# all.sh <one|scaled|two> <compat|classic>: under GNOME Shell on one screen, one at 133 %, or two; with the system's SDL (SDL2 on top of SDL3) or SDL2 itself
COMP=shell; H="$(cd "$(dirname "$0")" && pwd)"; R="$PWD"; export W216_OUT="$R/out"; mkdir -p out
mkdir -p /run/dbus; dbus-uuidgen --ensure; dbus-daemon --system --fork 2> /dev/null
rm -rf /run/systemd/seats          # no login manager here: GNOME Shell then does without
N="$R/b/new/win" F="$R/b/new/win_fixed" V="$R/b/old/win" M="$R/b/new/win_menu" S=14
one() { timeout 120 dbus-run-session -- bash "$H/case.sh" "$COMP" "$@" 2>&1 | grep -v "^dbus-daemon\|portal\|Gtk-WARNING\|^$"; }
OFF="VK_REC=0 VK_PRESENT_NOW=0" ALL="PS3_ASPECT=auto GT5_LAUNCH_WINDOW=borderless"
export W_FRAME=640x360
[ "$2" = classic ] && export W216_SDL="$R/sdl2/lib"
case "$1" in
one)    export W216_MON=800x600@60 ;;
scaled) export W216_MON=2560x1440@60 W216_SCALE=1.3333 ;;
two)    export W216_MON="1920x1080@60 2560x1440@60" ;;
esac
X="$R/b/new/win_real"; [ -x "$X" ] || X="$M"
export W_LATE=60
one real "$X" 25 $ALL
one real-windowed "$X" 25 PS3_ASPECT=auto GT5_LAUNCH_WINDOW=windowed
one real-windowed-off "$X" 25 PS3_ASPECT=auto GT5_LAUNCH_WINDOW=windowed $OFF
# the control: nobody asks for the window's events any more after 8 s. What do GNOME and the picture do then?
one deaf-old "$V" 30 W_DEAF=8
one deaf-real "$X" 30 $ALL W_DEAF=8
one deaf-real-off "$X" 30 $ALL $OFF W_DEAF=8
one deaf-loud "$X" 25 $ALL W_DEAF=8 WAYLAND_DEBUG=1
exit 0
