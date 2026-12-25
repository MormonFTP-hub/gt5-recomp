#!/usr/bin/env bash
# build.sh <folder of a release's sources> <out folder>: the window test with that release's own renderer.
# win: as released. win_fixed: the window of a fixed size (what v1.1.0 added to its creation taken out again).
# win_menu: win with the release's own in-game menu, which gets every event of the window first. win_real: that and its own pad code.
set -u
SRC="$(cd "$1" && pwd)"; mkdir -p "$2"; OUT="$(cd "$2" && pwd)"; HERE="$(cd "$(dirname "$0")" && pwd)"
B="$(tr -d '\r\n ' < "$SRC/GT5/patches/ps3recomp-base.txt")"; RC="$OUT/ps3recomp"
git clone --quiet --config core.autocrlf=false https://github.com/sp00nznet/ps3recomp.git "$RC" || exit 1
git -C "$RC" checkout --quiet --force "$B" && git -C "$RC" apply --whitespace=nowarn "$SRC/GT5/patches/ps3recomp.patch" || exit 1
cd "$RC" || exit 1
S=(); for f in libs/video/rsx_draw_engine.c libs/video/rsx_dispatch.c libs/video/rsx_vertex_compact.c libs/video/rsx_vertex_queue.c \
    libs/video/rsx_texture_layout.c libs/video/rsx_standin.c libs/video/rsx_scene.c libs/video/rsx_mem.c libs/video/rsx_vp_decompiler.c \
    libs/video/rsx_fp_decompiler.c libs/video/rsx_texpack.c libs/video/rsx_frame_rate.c libs/video/rsx_hlslc.c libs/video/display_aspect.c \
    runtime/platform/win32_compat.c runtime/settings/gt5_settings.c libs/video/tests/engine_test_host.c; do [ -f "$f" ] && S+=("$f"); done
F=(-O2 -g -w -D_GNU_SOURCE -std=gnu17 -msse4.1 -DPS3RECOMP_HAVE_SPIRV_TRANSLATION=1 -DPS3RECOMP_HAS_VULKAN=1
   -I include -I libs/video -I runtime/platform -I runtime/settings -I runtime/menu)
clang++ -O2 -w -D_GNU_SOURCE -std=c++17 -DPS3RECOMP_HAVE_SPIRV_TRANSLATION=1 -DPS3RECOMP_HAS_VULKAN=1 -I include -I libs/video -I runtime/platform -c libs/video/rsx_shader_spirv.cpp -o "$OUT/spirv.o" || exit 1
# the stub's screen shape gives way to the real one
clang "${F[@]}" -Dps3_display_window_size=stub_window_size -Dps3_display_picture_shape=stub_picture_shape -c libs/video/tests/vk_test_host.c -o "$OUT/host.o" || exit 1
L=(); for l in glslang SPIRV glslang-default-resource-limits MachineIndependent GenericCodeGen OSDependent SPIRV-Tools-opt SPIRV-Tools; do
    ls /usr/lib/lib$l.so /usr/lib/lib$l.a > /dev/null 2>&1 && L+=("-l$l"); done
cp libs/video/rsx_vulkan_backend.c libs/video/w216_fixed.c
sed -i 's/flags |= vk_window_mode_flags() | SDL_WINDOW_RESIZABLE;/flags |= vk_window_mode_flags();/; /SDL_SetWindowMinimumSize(s_vk.window/d' libs/video/w216_fixed.c
one() {   # one <name> <backend> [the menu's objects]
    local H="$OUT/host.o"; [ -n "${3:-}" ] && H="$OUT/host_menu.o"
    local A=("${F[@]}" "${S[@]}" "$2" "$HERE/win.c" "$H" ${3:-} "$OUT/spirv.o" -Wl,--start-group "${L[@]}" -Wl,--end-group $(pkg-config --cflags --libs sdl2) -Wl,-z,muldefs)
    clang "${A[@]}" -Wl,--warn-unresolved-symbols -o "$OUT/$1" -lstdc++ -lpthread -ldl -lm 2> "$OUT/$1.txt" || { grep -E "error|undefined" "$OUT/$1.txt" | head -30; exit 1; }
    # what is still missing does nothing here
    grep -oE "undefined reference to [\`'][A-Za-z0-9_]+'" "$OUT/$1.txt" | sed -E "s/.*[\`'](.*)'/\1/" | sort -u > "$OUT/$1.missing"
    if [ -s "$OUT/$1.missing" ]; then
        echo "$1, stand-ins that do nothing: $(tr '\n' ' ' < "$OUT/$1.missing")"
        sed 's/.*/long &(void) { return 0; }/' "$OUT/$1.missing" > "$OUT/$1.missing.c"
        clang -w -fno-builtin -c "$OUT/$1.missing.c" -o "$OUT/$1.missing.o" &&
        clang "${A[@]}" "$OUT/$1.missing.o" -o "$OUT/$1" -lstdc++ -lpthread -ldl -lm 2> "$OUT/$1.txt" || { grep -E "error|undefined" "$OUT/$1.txt" | head -30; exit 1; }
    fi
    echo "built $OUT/$1"
}
one win libs/video/rsx_vulkan_backend.c
cmp -s libs/video/rsx_vulkan_backend.c libs/video/w216_fixed.c && exit 0
one win_fixed libs/video/w216_fixed.c
G="$SRC/GT5"; IG="$G/third_party/imgui"
[ -f "$IG/backends/imgui_impl_vulkan.cpp" ] || exit 0
MD=(-O1 -g -w -D_GNU_SOURCE -DVK_NO_PROTOTYPES -DIMGUI_DISABLE_DEMO_WINDOWS -DIMGUI_DISABLE_DEBUG_TOOLS -DIMGUI_DISABLE_OBSOLETE_FUNCTIONS
    -I "$G/src/menu" -I "$G/src" -I "$G/linux" -I "$IG" -I "$IG/backends" -I runtime/settings -I runtime/platform -I include -I libs/codec -I libs/video $(pkg-config --cflags sdl2))
{ clang "${F[@]}" -Dps3_display_window_size=stub_window_size -Dps3_display_picture_shape=stub_picture_shape $(grep -oE "\bg?_?gt5_menu_[a-z_]+\(" libs/video/tests/vk_test_host.c | tr -d '(' | sort -u | sed 's/.*/-D&=stub_&/') \
      -Dg_gt5_menu_times=stub_times -c libs/video/tests/vk_test_host.c -o "$OUT/host_menu.o"
  O=""; n=0
  for f in "$G"/src/menu/{gt5_menu,gt5_menu_ui,gt5_menu_vk,gt5_menu_sdl,gt5_menu_rows,gt5_drift_ui,gt5_shot_file,gt5_cover,gt5_shot_vk,gt5_look,gt5_look_files,gt5_look_vk}.cpp "$G/src/gt5_hud_layout.cpp" \
           "$IG"/{imgui,imgui_draw,imgui_tables,imgui_widgets}.cpp "$IG/backends/imgui_impl_vulkan.cpp" "$HERE/menu_host.cpp"; do
      n=$((n+1)); clang++ "${MD[@]}" -std=c++20 -c "$f" -o "$OUT/m$n.o" & O="$O $OUT/m$n.o"; [ $((n % 4)) = 0 ] && wait
  done; wait
  clang "${MD[@]}" -std=gnu17 -c "$G/src/menu/gt5_binds.c" -o "$OUT/mb.o"; clang "${MD[@]}" -std=gnu17 -c libs/system/ps3_ask.c -o "$OUT/ma.o"
} > "$OUT/menu.txt" 2>&1
grep -E "error" "$OUT/menu.txt" | head -20
( one win_menu libs/video/rsx_vulkan_backend.c "$O $OUT/mb.o $OUT/ma.o" )
{ clang "${F[@]}" $(pkg-config --cflags sdl2) -I libs/input -c libs/input/cellPad.c -o "$OUT/p1.o"; clang "${F[@]}" -I libs/input -c libs/input/input_layer.c -o "$OUT/p2.o"
  clang "${F[@]}" -c "$HERE/pad_host.c" -o "$OUT/p3.o"; } > "$OUT/pad.txt" 2>&1; grep error "$OUT/pad.txt" | head
( one win_real libs/video/rsx_vulkan_backend.c "$OUT/p1.o $OUT/p2.o $O $OUT/mb.o $OUT/ma.o $OUT/p3.o" )
exit 0
