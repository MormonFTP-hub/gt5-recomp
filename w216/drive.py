"""drive.py <seconds> <folder> <shell|mutter>: a hand and an eye for one run of the window test, through mutter's own D-Bus parts.
Every second a key; a click at the start; every three seconds a picture of the screen (GNOME Shell only) and the number its colour says."""
import os, sys, time
import gi
gi.require_version("Gio", "2.0")
from gi.repository import Gio, GLib

secs, out, comp = float(sys.argv[1]), sys.argv[2], sys.argv[3]
bus = Gio.bus_get_sync(Gio.BusType.SESSION, None)
def call(name, path, iface, method, args=None, wait=8000):
    return bus.call_sync(name, path, iface, method, args, None, Gio.DBusCallFlags.NONE, wait, None)

t0 = time.monotonic()
said = set()
def say(*a):
    print("[eye] %5.1f" % (time.monotonic() - t0), *a, flush=True)
RD = "org.gnome.Mutter.RemoteDesktop"
ses = None
try:
    ses = call(RD, "/org/gnome/Mutter/RemoteDesktop", RD, "CreateSession").unpack()[0]
    call(RD, ses, RD + ".Session", "Start")
except GLib.Error as e:
    say("no input session:", e.message)
def hand(method, sig, *a):
    if ses is None:
        return
    try:
        call(RD, ses, RD + ".Session", method, GLib.Variant(sig, a))
    except GLib.Error as e:
        if method not in said:
            said.add(method); say(method, "refused:", e.message)

def shell(js):
    try:
        return call("org.gnome.Shell", "/org/gnome/Shell", "org.gnome.Shell", "Eval", GLib.Variant("(s)", (js,))).unpack()
    except GLib.Error as e:
        return (False, e.message)

WINS = ("global.get_window_actors().map(a => { const w = a.meta_window, r = w.get_frame_rect(); return w.get_title().slice(0, 30) + ' ' + r.width + 'x' + r.height + '+' + r.x + '+' + r.y"
        " + ' full ' + w.is_fullscreen() + ' focus ' + w.has_focus() + ' alive ' + (w.is_alive === undefined ? '?' : w.is_alive) + ' client ' + w.get_client_type()"
        " + ' actor ' + a.width + 'x' + a.height + ' visible ' + a.visible + ' frozen ' + (a.is_frozen === undefined ? '?' : a.is_frozen()); }).join(' | ')")
CENTRE = ("(() => { const a = global.get_window_actors().find(a => a.meta_window.get_title().startsWith('Gran')); if (!a) return '';"
          " const r = a.meta_window.get_frame_rect(); return Math.round(r.x + r.width / 2) + ' ' + Math.round(r.y + r.height / 2); })()")
def to_window():
    """the pointer onto the middle of the window: into the screens' corner first, there is only a relative motion without a screen cast"""
    m = shell(CENTRE)[1].strip('"').split() if comp == "shell" else []
    hand("NotifyPointerMotionRelative", "(dd)", -20000.0, -20000.0)
    x, y = (float(m[0]), float(m[1])) if len(m) == 2 else (300.0, 200.0)
    hand("NotifyPointerMotionRelative", "(dd)", x, y)
    return m
last = [None]
def look(k):
    if comp != "shell":
        return
    say("windows:", shell(WINS)[1])
    f = os.path.join(out, "shot%d.png" % k)
    try:
        call("org.gnome.Shell.Screenshot", "/org/gnome/Shell/Screenshot", "org.gnome.Shell.Screenshot", "Screenshot", GLib.Variant("(bbs)", (False, False, f)))
    except GLib.Error as e:
        say("no picture of the screen:", e.message); return
    try:
        gi.require_version("GdkPixbuf", "2.0")
        from gi.repository import GdkPixbuf
        p = GdkPixbuf.Pixbuf.new_from_file(f)
        w, h, n, rs, d = p.get_width(), p.get_height(), p.get_n_channels(), p.get_rowstride(), p.get_pixels()
        def at(x, y):
            i = int(y * h) * rs + int(x * w) * n
            return tuple(d[i:i + 3])
        c = at(0.25, 0.3)
        no = c[0] >> 4 | (c[1] >> 4) << 4 | (c[2] >> 4) << 8
        say("shot %d: %dx%d, colour %s = picture %d%s; right %s, corner %s" % (k, w, h, c, no, " (THE SAME AS BEFORE)" if (no, at(0.75, 0.3)) == last[0] else "", at(0.75, 0.3), at(0.01, 0.01)))
        last[0] = (no, at(0.75, 0.3))
    except Exception as e:
        say("shot not read:", e)

if comp == "shell":
    say("overview away:", shell("Main.overview.hide(); 'ok'"))
k, clicked, shots = 0, False, 0
while time.monotonic() - t0 < secs:
    t = time.monotonic() - t0
    if t > 4 and not clicked:
        clicked = True
        say("pointer to", to_window(), "of", shell("global.get_pointer().join(' ')")[1])
        hand("NotifyPointerButton", "(ib)", 272, True); hand("NotifyPointerButton", "(ib)", 272, False)
    if t > 4:
        k += 1
        if k % 4 == 0:
            to_window()
        hand("NotifyPointerMotionRelative", "(dd)", 5.0 if k & 1 else -5.0, 3.0 if k & 1 else -3.0)
        hand("NotifyKeyboardKeycode", "(ub)", 30, True); time.sleep(0.15); hand("NotifyKeyboardKeycode", "(ub)", 30, False)
    if t > 3 + (3 if secs < 30 else 6) * shots:
        shots += 1
        look(shots)
    if t > 4:                    # a mouse on the move: about 250 places a second
        end = time.monotonic() + 0.85
        n = 0
        while time.monotonic() < end:
            n += 1
            hand("NotifyPointerMotionRelative", "(dd)", 2.0 if n & 32 else -2.0, 1.0 if n & 16 else -1.0)
            time.sleep(0.003)
    else:
        time.sleep(0.85)
say("end, %d keys" % k)
