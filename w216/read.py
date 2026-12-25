"""read.py <folder> <name>: what one run says of itself, in a few lines."""
import re, sys
from pathlib import Path
O, name = Path(sys.argv[1]), sys.argv[2]
def text(n):
    p = O / n
    return p.read_text(errors="replace").splitlines() if p.exists() else []
g, c, e = text("game.txt"), text("comp.txt"), text("eye.txt")
print("=" * 20, name, "=" * 20)
w = [l for l in g if l.startswith("[w]") or "window swapchain" in l or "record thread" in l or "[menu" in l or "in-game menu" in l or "libdecor" in l or "the window is" in l or "SDL video driver" in l or "continuing headless" in l or "vkpace" in l or l.startswith("exit ")]
t = [l for l in w if l.startswith("[w] t=")]
rest = [l for l in w if not l.startswith("[w] t=")]
rest = [l for l in rest if "a key is down" not in l] + ["[w] %d times a key" % sum("a key is down" in l for l in rest)]
for l in rest[:22]:
    print("  ", l[:230])
for l in t[:2] + t[2:-2:4] + t[-2:]:
    print("  ", l[:230])
wl = [l for l in g if re.search(r"\w+[#@]\d+\.\w+\(", l)]
if wl:
    def n(p): return sum(1 for l in wl if re.search(p, l))
    print("   wayland: ping %d pong %d | xdg_surface.configure %d ack %d | toplevel.configure %d | keys %d | surface commits %d | buffer attach %d | frame done %d" % (
        n(r"xdg_wm_base[#@]\d+\.ping"), n(r"xdg_wm_base[#@]\d+\.pong"), n(r"xdg_surface[#@]\d+\.configure"), n(r"xdg_surface[#@]\d+\.ack_configure"),
        n(r"xdg_toplevel[#@]\d+\.configure\("), n(r"wl_keyboard[#@]\d+\.key\("), n(r"wl_surface[#@]\d+\.commit"), n(r"wl_surface[#@]\d+\.attach"), n(r"wl_callback[#@]\d+\.done")))
    for p in (r"xdg_wm_base[#@]\d+\.p[io]ng", r"(xdg_surface[#@]\d+\.(ack_)?configure|xdg_toplevel[#@]\d+\.(configure\(|set_fullscreen|set_m))"):
        x = [l for l in wl if re.search(p, l)]
        for l in x[:8] + (["   ..."] if len(x) > 12 else []) + x[8:][-4:]:
            print("     ", l.strip()[:200])
p = [l for l in c if re.search(r"\bping|\bpong|not responding|alive", l, re.I)]
print("   compositor: %d lines, %d of pings" % (len(c), len(p)))
for l in p[:6] + p[6:][-4:]:
    print("     ", l[:220])
for l in e[:30]:
    print("  ", l[:330])
