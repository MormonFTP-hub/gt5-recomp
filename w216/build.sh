#!/usr/bin/env bash
# build.sh <folder of a release's sources> <out folder>: the window test with that release's own renderer.
# win: as released. win_fixed: the window of a fixed size (what v1.1.0 added to its creation taken out again).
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
one() {   # one <name> <backend>
    clang "${F[@]}" "${S[@]}" "$2" "$HERE/win.c" "$OUT/host.o" "$OUT/spirv.o" -Wl,--start-group "${L[@]}" -Wl,--end-group $(pkg-config --cflags --libs sdl2) \
        -Wl,--warn-unresolved-symbols -o "$OUT/$1" -lstdc++ -lpthread -ldl -lm 2> "$OUT/$1.txt" || { grep -E "error|undefined" "$OUT/$1.txt" | head -30; exit 1; }
    grep -oE "undefined reference to .*|undefined symbol: .*" "$OUT/$1.txt" | sort -u | head -20
    echo "built $OUT/$1"
}
one win libs/video/rsx_vulkan_backend.c
cmp -s libs/video/rsx_vulkan_backend.c libs/video/w216_fixed.c || one win_fixed libs/video/w216_fixed.c
exit 0
