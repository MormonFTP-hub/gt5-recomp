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
one old "$V" $S
one none "$F" $S $OFF
one shape "$F" $S PS3_ASPECT=auto $OFF
one record "$F" $S
one resizable "$N" $S $OFF
one all "$N" $S $ALL
one all-busy "$N" 25 $ALL W_BUSY=6
[ -x "$M" ] && one menu "$M" 45 $ALL GT5_MENU_TEST=8
[ -x "$M" ] && one menu-off "$M" 25 $ALL $OFF GT5_MENU_TEST=8
one all-loud "$N" $S $ALL WAYLAND_DEBUG=1
head -40 "$W216_OUT/shell-all/scale.txt" 2> /dev/null
exit 0
