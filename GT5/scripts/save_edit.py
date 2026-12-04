#!/usr/bin/env python3
r"""Show and change the credits and the A-Spec and B-Spec levels in GT5's save.

Run it with the install's own Python, from the GT5 folder, with the game closed:

    ..\venv\Scripts\python.exe scripts\save_edit.py show
    ..\venv\Scripts\python.exe scripts\save_edit.py set --credits 500000
    ..\venv\Scripts\python.exe scripts\save_edit.py set --aspec-level 20 --bspec-level 20

Commands:
  show    Print the save's credits, A-Spec and B-Spec levels and experience.
  set     Change the ones named. The whole save is backed up first (save_backup.py: GT5\save_backups, the
          launcher's Restore a backup... puts it back), then only those numbers are written.

Options:
  --credits N      0 to 20,000,000 (the most the game itself lets you hold).
  --aspec-level N  A-Spec level, 0 to 40.
  --bspec-level N  B-Spec level, 0 to 40.
  --aspec-exp N    A-Spec experience points, 0 to 99,999,999 (see below).
  --bspec-exp N    B-Spec experience points, 0 to 99,999,999.
  --gt5 DIR        The GT5 folder (default: the one this script is in).
  --title-id ID    Which save, when there is more than one release's (e.g. BCES00569).
  --force          Change the save even though gt5.exe is running (the game writes its own copy back later).
  --json           One line of JSON instead of sentences (the launcher's window).

With a higher level in the save, the game tells you level by level what it opens the next time you go into
GT Mode, with its own messages. The experience points stay as they are unless you set them too. Points
alone do not change the level the game shows. What the game does with a level set here the next time you
earn points has not been tried.

How the file works (found in the file itself): savedata\<title>-GAME\GT5.0 is a 32-byte header (two words
that depend on the game's version, then the sizes of two blocks) followed by the two blocks. A block is
0x0E, the offset of its table of names, one value and the table. Values carry a kind byte: 01 02 03 04
signed numbers of 1, 2, 4 and 8 bytes, 05 a float, 06 bytes with a length, 07 a name from the table, 08 a
list, 09 a map, 0A an object, 0C 0D 0E 0F unsigned numbers of 1, 2, 4 and 8 bytes, 00 nothing. The first
block is the game's own tree of settings and progress (user_profile/cash, aspec_point, bspec_point,
aspec_lv, bspec_lv); the second holds one SQLite database (the garage and the event results). Numbers are
changed in place, so the file keeps its size and everything else in it its place.
"""
import argparse
import json
import os
import re
import struct
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(Path(__file__).resolve().parent))

CREDITS_MAX = 20000000
EXP_MAX = 99999999
LEVEL_MAX = 40
FIELDS = {"credits": "user_profile/cash", "aspec_exp": "user_profile/aspec_point", "bspec_exp": "user_profile/bspec_point",
          "aspec_level": "user_profile/aspec_lv", "bspec_level": "user_profile/bspec_lv"}
FMT = {1: ">b", 2: ">h", 3: ">i", 4: ">q", 0x0C: ">B", 0x0D: ">H", 0x0E: ">I", 0x0F: ">Q"}


class Fail(Exception):
    def __init__(self, why, text):
        super().__init__(text)
        self.why, self.text = why, text


class Layout(Exception):
    pass


def _index(b, p):
    v = b[p]
    if v < 0x80:
        return v, p + 1
    if v < 0xC0:
        return ((v & 0x3F) << 8) | b[p + 1], p + 2
    raise Layout("an index of more than two bytes")


def _names(b, off):
    n, p = _index(b, off)
    out = []
    for _ in range(n):
        ln, p = _index(b, p)
        out.append(b[p:p + ln].decode("utf-8", "replace"))
        p += ln
    return out, p


def _walk(b, p, tab, spans, path, depth=0):
    """One value at p: returns (a key for it when it can be one, the place after it). Plain numbers are noted
    in spans as path -> (place of the kind byte, kind)."""
    if depth > 64:
        raise Layout("values nested too deep")
    t = b[p]
    at = p
    p += 1
    key = None
    if t in (1, 0x0C):
        key, p = b[p], p + 1
    elif t in (2, 0x0D):
        key, p = struct.unpack_from(">H", b, p)[0], p + 2
    elif t in (3, 0x0E):
        key, p = struct.unpack_from(">I", b, p)[0], p + 4
    elif t in (4, 0x0F):
        key, p = struct.unpack_from(">Q", b, p)[0], p + 8
    elif t == 5:
        p += 4
    elif t == 6:
        p += 4 + struct.unpack_from(">I", b, p)[0]
    elif t == 7:
        i, p = _index(b, p)
        key = tab[i]
    elif t == 8:
        n = struct.unpack_from(">I", b, p)[0]
        p += 4
        for k in range(n):
            _, p = _walk(b, p, tab, spans, path + (str(k),), depth + 1)
    elif t == 9:
        n = struct.unpack_from(">I", b, p)[0]
        p += 4
        for _ in range(n):
            k, p = _walk(b, p, tab, None, path, depth + 1)
            _, p = _walk(b, p, tab, spans, path + (str(k),), depth + 1)
    elif t == 0x0A:
        _, p = _walk(b, p, tab, spans, path, depth + 1)
    elif t != 0:
        raise Layout("a value of a kind not known (%#x)" % t)
    if p > len(b):
        raise Layout("a value runs past the end")
    if spans is not None and t in FMT:
        spans["/".join(path)] = (at, t)
    return key, p


def read_file(path):
    """The file's bytes and, for the first block, where each plain number is: path -> (offset in the file of
    the number itself, kind)."""
    raw = Path(path).read_bytes()
    try:
        if len(raw) < 48:
            raise Layout("too short")
        n1, n2 = struct.unpack_from(">II", raw, 8)
        if 32 + n1 + n2 != len(raw) or n1 < 16 or any(raw[16:32]):
            raise Layout("the header's sizes do not fill the file")
        b = raw[32:32 + n1]
        if b[0] != 0x0E:
            raise Layout("the first block does not start as expected")
        off = struct.unpack_from(">I", b, 1)[0]
        if not 5 < off < len(b):
            raise Layout("no table of names")
        tab, end = _names(b, off)
        spans = {}
        _, p = _walk(b, 5, tab, spans, ())
        if p != off or end != len(b):
            raise Layout("the block's parts do not meet")
    except (Layout, IndexError, struct.error) as e:
        raise Fail("layout", "The save file is laid out in a way this tool does not know (%s); nothing was changed" % e)
    return raw, {k: (32 + at + 1, t) for k, (at, t) in spans.items()}


def values(raw, spans):
    out = {}
    for name, path in FIELDS.items():
        if path not in spans:
            raise Fail("layout", "The save file has no %s; nothing was changed" % path)
        at, t = spans[path]
        out[name] = struct.unpack_from(FMT[t], raw, at)[0]
    return out


def save_folders(gt5, title_id=None):
    sd = Path(gt5) / "gamedata" / "dev_hdd0" / "home" / "00000001" / "savedata"
    found = []
    if sd.is_dir():
        for d in sorted(sd.iterdir()):
            m = re.fullmatch(r"([A-Z]{4}\d{5})-GAME", d.name)
            if m and (d / "GT5.0").is_file() and (not title_id or m.group(1) == title_id):
                found.append((m.group(1), d))
    if not found:
        raise Fail("nosave", "There's no save yet: play the game once first")
    if len(found) > 1:
        raise Fail("many", "This install has saves of more than one release (%s): pick one with --title-id"
                   % ", ".join(t for t, _ in found))
    tid, game = found[0]
    if any(re.fullmatch(r"GT5\.[1-9]\d*", f.name) for f in game.iterdir()):
        raise Fail("layout", "The save is in more than one file, which this tool does not know; nothing was changed")
    bkup = sd / (tid + "-BKUP") / "GT5.0"
    return tid, game / "GT5.0", bkup if bkup.is_file() else None


def write_file(path, data):
    tmp = Path(str(path) + ".part")
    try:
        tmp.write_bytes(data)
        os.replace(tmp, path)
    except OSError as e:
        try:
            tmp.unlink()
        except OSError:
            pass
        raise Fail("io", "The save couldn't be written (%s)" % (e.strerror or e))


def cmd_show(a):
    tid, game, _ = save_folders(a.gt5, a.title_id)
    raw, spans = read_file(game)
    r = values(raw, spans)
    r["title_id"] = tid
    return r, ("%s: %s credits; A-Spec level %d (%s experience); B-Spec level %d (%s experience)"
               % (tid, format(r["credits"], ","), r["aspec_level"], format(r["aspec_exp"], ","), r["bspec_level"],
                  format(r["bspec_exp"], ",")))


def cmd_set(a):
    want = {}
    for name, v, top in (("credits", a.credits, CREDITS_MAX), ("aspec_level", a.aspec_level, LEVEL_MAX),
                         ("bspec_level", a.bspec_level, LEVEL_MAX), ("aspec_exp", a.aspec_exp, EXP_MAX),
                         ("bspec_exp", a.bspec_exp, EXP_MAX)):
        if v is None:
            continue
        if not 0 <= v <= top:
            raise Fail("range", "%s has to be between 0 and %s" % (name.replace("_", " "), format(top, ",")))
        want[name] = v
    if not want:
        raise Fail("nothing", "Name at least one of --credits, --aspec-level, --bspec-level, --aspec-exp and --bspec-exp")
    import save_backup
    if save_backup.game_running() and not a.force:
        raise Fail("game", "Close the game first: it keeps the save in memory and writes it back")
    tid, game, bkup = save_folders(a.gt5, a.title_id)
    raw, spans = read_file(game)
    before = values(raw, spans)
    changed = {k: v for k, v in want.items() if before[k] != v}
    r = dict(before)
    r.update({"title_id": tid, "changed": sorted(changed), "backup": ""})
    if not changed:
        return r, "Nothing to change: the save already has those numbers."
    try:
        made = save_backup.backup(a.gt5, "before the save was edited", True)
    except save_backup.Fail as e:
        raise Fail("backup", "The save couldn't be backed up first (%s); nothing was changed" % e.text)
    r["backup"] = made["name"]
    for path, own in ((game, True), (bkup, False)):
        if path is None:
            continue
        try:
            data, sp = (raw, spans) if own else read_file(path)
            values(data, sp)
        except Fail:
            if own:
                raise
            continue                                   # the game's second copy is in a shape not known: left as it is
        out = bytearray(data)
        for k, v in changed.items():
            at, t = sp[FIELDS[k]]
            struct.pack_into(FMT[t], out, at, v)
        write_file(path, bytes(out))
    r.update(changed)
    return r, ("Saved: %s. The save as it was is in %s (GT5\\save_backups)."
               % (", ".join("%s %s" % (k.replace("_", " "), format(v, ",")) for k, v in sorted(changed.items())), made["name"]))


def main():
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    ap.add_argument("what", choices=["show", "set"])
    ap.add_argument("--credits", type=int)
    ap.add_argument("--aspec-level", type=int)
    ap.add_argument("--bspec-level", type=int)
    ap.add_argument("--aspec-exp", type=int)
    ap.add_argument("--bspec-exp", type=int)
    ap.add_argument("--gt5", default=str(ROOT))
    ap.add_argument("--title-id")
    ap.add_argument("--force", action="store_true")
    ap.add_argument("--json", action="store_true")
    a = ap.parse_args()
    for s in (sys.stdout, sys.stderr):
        try:
            s.reconfigure(encoding="utf-8")
        except (AttributeError, ValueError):
            pass
    try:
        r, text = cmd_show(a) if a.what == "show" else cmd_set(a)
    except Fail as e:
        print(json.dumps({"ok": False, "why": e.why, "text": e.text}) if a.json else e.text)
        return 1
    except OSError as e:
        text = "The save couldn't be read (%s)" % (e.strerror or e)
        print(json.dumps({"ok": False, "why": "io", "text": text}) if a.json else text)
        return 1
    r["ok"] = True
    print(json.dumps(r) if a.json else text)
    return 0


if __name__ == "__main__":
    sys.exit(main())
