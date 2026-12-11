#!/usr/bin/env python3
r"""Show and change the credits, the A-Spec and B-Spec levels, the garage and the gifts in GT5's save.

Run it with the install's own Python, from the GT5 folder, with the game closed:

    ..\venv\Scripts\python.exe scripts\save_edit.py show
    ..\venv\Scripts\python.exe scripts\save_edit.py set --credits 500000
    ..\venv\Scripts\python.exe scripts\save_edit.py set --aspec-level 20 --bspec-level 20
    ..\venv\Scripts\python.exe scripts\save_edit.py garage
    ..\venv\Scripts\python.exe scripts\save_edit.py add-car --label s14_silvia_qs_aero_96

Commands:
  show        Print the save's credits, A-Spec and B-Spec levels and experience.
  set         Change the ones named. The whole save is backed up first (save_backup.py: GT5\save_backups, the
              launcher's Restore a backup... puts it back), then only those numbers are written.
  garage      List the cars in the garage (number, name, colour, the one you drive) and the gifts waiting in
              GT Mode's Gifts (car coupons and paint items).
  cars        List the cars the game itself can give (the labels add-car takes), read from the save's db\system.db.
  add-car     --label L [--count N]: put a Special Car Coupon for that car into Gifts, as the game does for a
              prize car. Open it in GT Mode (Gifts) and the game makes the car and puts it in the garage itself.
  remove-car  --id N: take car number N out of the garage (not the car you drive, not the last car).
  add-paint   --gift N [--count K]: K more copies (default 1) of paint item N that is already in Gifts.
  remove-gift --id N: take a car coupon or a paint item out of Gifts.
  Every change backs the whole save up first, like set.

Options:
  --credits N      0 to 20,000,000 (the most the game itself lets you hold).
  --aspec-level N  A-Spec level, 0 to 40.
  --bspec-level N  B-Spec level, 0 to 40.
  --aspec-exp N    A-Spec experience points, 0 to 99,999,999 (see below).
  --bspec-exp N    B-Spec experience points, 0 to 99,999,999.
  --gt5 DIR        The GT5 folder (default: the one this script is in).
  --title-id ID    Which save, when there is more than one release's (e.g. BCES00569).
  --label L        add-car: the car's label, as `cars` lists it (e.g. beat_f_92).
  --id N           remove-car: the car's number in `garage`; remove-gift: the gift's number.
  --gift N         add-paint: the number of a paint item in Gifts.
  --count N        add-car: 1 to 10 coupons; add-paint: 1 to 20 copies.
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

The garage and the gifts are rows of that database (t_garage, t_itembox_user). For them the database is changed
with SQLite itself and put back as the second block; the header's size of block 2 follows, the header's other
words, block 1 and the second block's name table stay byte for byte. A car the game gives (a level, licence or
event prize) arrives as a Special Car Coupon in t_itembox_user (the gift item presentcar_ticket_00, the car's label
in its code column): add-car writes such a coupon and lets the game make the car, because a car's own data in the
garage (its carparameter, 640 bytes of parts and settings) is not worked out here. Which cars the game gives comes
from its own tables in db\system.db (t_presentcar, t_usedcar), read with course_tracks.py's save key.
"""
import argparse
import json
import os
import re
import shutil
import sqlite3
import struct
import sys
import tempfile
import time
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
    return parse(Path(path).read_bytes())


def parse(raw):
    """read_file for bytes already read."""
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


# ---------------------------------------------------------------- the garage and the gifts (the second block's database)
JD_1970 = 210866760000                 # the database keeps times as seconds since the Julian day epoch
COUPON_ITEM = "presentcar_ticket_00"   # the game's Special Car Coupon: the car is the label in the gift's code column
CAR_GIFT = (9, 901)                    # (type, category): SPECIAL ITEM / Free Car Gift Card
PAINT_GIFT = (6, 601)                  # GT AUTO / Color Paint
MAX_ADD_CARS, MAX_ADD_PAINT = 10, 20
GIFTS_MAX = 7000                       # user_profile/itembox/max_itembox, when the save does not say
RIDING, FRIEND = "user_profile/garage/riding_id", "user_profile/garage/friend_car_id"
GAMEDAY, GIFTS_ROOM = "user_profile/gameday", "user_profile/itembox/max_itembox"


def db_block(raw):
    """The second block as (where its SQLite bytes start in the file, how many there are, its table of names)."""
    try:
        n1, n2 = struct.unpack_from(">II", raw, 8)
        b = raw[32 + n1:]
        if len(b) != n2 or len(b) < 27 or b[0] != 0x0E or b[5] != 6:
            raise Layout("the second block is not one database")
        off = struct.unpack_from(">I", b, 1)[0]
        n = struct.unpack_from(">I", b, 6)[0]
        if 10 + n != off or off >= len(b):
            raise Layout("the second block's parts do not meet")
        _, end = _names(b, off)
        if end != len(b):
            raise Layout("the second block's names do not end it")
        if b[10:26] != b"SQLite format 3\0":
            raise Layout("the second block is not a SQLite database")
    except (Layout, IndexError, struct.error) as e:
        raise Fail("layout", "The save file is laid out in a way this tool does not know (%s); nothing was changed" % e)
    return 32 + n1 + 10, n, b[off:]


def with_db(raw, db):
    """The file with another database in its second block: the header's size of block 2 and the block's own offset
    and length follow it; the header's other words, block 1 and the block's table of names stay as they are."""
    n1 = struct.unpack_from(">I", raw, 8)[0]
    _, _, names = db_block(raw)
    b2 = b"\x0e" + struct.pack(">I", 10 + len(db)) + b"\x06" + struct.pack(">I", len(db)) + db + names
    head = bytearray(raw[:32])
    struct.pack_into(">I", head, 12, len(b2))
    return bytes(head) + raw[32:32 + n1] + b2


class Db:
    """A database (the save's, or system.db's) in a file of its own for SQLite, in a temporary folder."""

    # Header fields a SQLite of today fills in that the game's (older) SQLite leaves 0: the size in pages (+28),
    # version-valid-for (+92) and the SQLite version (+96). Put back to 0 when they were 0, so the file looks as the
    # game's own writes do (a SQLite of today then takes the size from the file, as the game's does).
    LATER_FIELDS = ((28, 4), (92, 8))

    def __init__(self, data):
        self.dir = tempfile.mkdtemp(prefix="gt5_save_")
        self.path = os.path.join(self.dir, "save.sqlite")
        with open(self.path, "wb") as f:
            f.write(data)
        self.zero = [(o, n) for o, n in self.LATER_FIELDS if not any(data[o:o + n])]
        self.con = sqlite3.connect(self.path)

    def cols(self, table):
        return [r[1] for r in self.con.execute("PRAGMA table_info(%s)" % table)]

    def rows(self, sql, args=()):
        cur = self.con.execute(sql, args)
        names = [c[0] for c in cur.description]
        return [dict(zip(names, r)) for r in cur.fetchall()]

    def done(self):
        """Commit, let SQLite check the whole file, and hand back its bytes."""
        self.con.commit()
        self.con.close()
        self.con = None
        data = bytearray(Path(self.path).read_bytes())
        for o, n in self.zero:
            data[o:o + n] = bytes(n)
        Path(self.path).write_bytes(bytes(data))
        self.con = sqlite3.connect(self.path)
        ok = self.con.execute("PRAGMA integrity_check").fetchone()[0]
        self.con.close()
        self.con = None
        if ok != "ok":
            raise Fail("check", "The changed save failed SQLite's own check (%s); nothing was changed" % ok)
        if Path(self.path).read_bytes() != bytes(data):
            raise Fail("check", "SQLite changed the save again while checking it; nothing was changed")
        return bytes(data)

    def close(self):
        if self.con is not None:
            self.con.close()
            self.con = None
        shutil.rmtree(self.dir, ignore_errors=True)


def _decode(b, p, tab, depth=0):
    """One value of the block format as Python (maps as dicts, lists, blobs as bytes): (value, place after it)."""
    if depth > 32:
        raise Layout("values nested too deep")
    t = b[p]
    p += 1
    if t in FMT:
        w = struct.calcsize(FMT[t])
        return struct.unpack_from(FMT[t], b, p)[0], p + w
    if t == 5:
        return struct.unpack_from(">f", b, p)[0], p + 4
    if t == 6:
        n = struct.unpack_from(">I", b, p)[0]
        return bytes(b[p + 4:p + 4 + n]), p + 4 + n
    if t == 7:
        i, p = _index(b, p)
        return tab[i], p
    if t == 8:
        n = struct.unpack_from(">I", b, p)[0]
        p += 4
        out = []
        for _ in range(n):
            v, p = _decode(b, p, tab, depth + 1)
            out.append(v)
        return out, p
    if t == 9:
        n = struct.unpack_from(">I", b, p)[0]
        p += 4
        out = {}
        for _ in range(n):
            k, p = _decode(b, p, tab, depth + 1)
            v, p = _decode(b, p, tab, depth + 1)
            out[k] = v
        return out, p
    if t == 0x0A:
        return _decode(b, p, tab, depth + 1)
    if t == 0:
        return None, p
    raise Layout("a value of a kind not known (%#x)" % t)


def car_data(blob):
    """What is known of a car's carparameter column: the block format again, {version, data}, data 640 bytes with the
    car's code (its row in the car database) at +0x84 and its colour number at +0x90. None in another shape."""
    try:
        if not blob or blob[0] != 0x0E:
            return None
        off = struct.unpack_from(">I", blob, 1)[0]
        tab, end = _names(blob, off)
        v, p = _decode(blob, 5, tab)
        if p != off or end != len(blob) or not isinstance(v, dict):
            return None
        d = v.get("data")
        if not isinstance(d, bytes) or len(d) < 0x94:
            return None
        return {"version": v.get("version"), "size": len(d), "code": struct.unpack_from(">I", d, 0x84)[0], "colour": d[0x90]}
    except (Layout, IndexError, struct.error, TypeError):
        return None


def _day(v):
    """A database time as yyyy-mm-dd; '' when it is not a date after 1971 (early saves of the port have 1970)."""
    try:
        t = int(v) - JD_1970
        return time.strftime("%Y-%m-%d", time.gmtime(t)) if t >= 366 * 86400 else ""
    except (TypeError, ValueError, OverflowError, OSError):
        return ""


def _num(raw, spans, path, default=None):
    if path not in spans:
        return default
    at, t = spans[path]
    return struct.unpack_from(FMT[t], raw, at)[0]


def view(raw, spans, d):
    """The garage and the gifts of one copy of the save, as the launcher's window shows them."""
    riding, friend = _num(raw, spans, RIDING, -1), _num(raw, spans, FRIEND, -1)
    cars = []
    for r in d.rows("SELECT * FROM t_garage ORDER BY garage_id"):
        cp = car_data(r.get("carparameter"))
        cars.append({"id": r["garage_id"], "code": r.get("car_code"), "name": r.get("name_EN") or "",
                     "name_jp": r.get("name_JP") or "", "maker": r.get("tuner_label") or "", "year": r.get("year"),
                     "colour": r.get("color"), "paint": r.get("paint_color"), "pp": r.get("pp"), "power": r.get("power"),
                     "mass": r.get("mass"), "drive": r.get("drive_train") or "", "country": r.get("country") or "",
                     "favourite": bool(r.get("favorite")), "odometer": r.get("odometer"), "got": _day(r.get("obtained_date")),
                     "in_use": r["garage_id"] == riding, "friend": r["garage_id"] == friend,
                     "data_ok": bool(cp and cp["code"] == r.get("car_code") and cp["colour"] == r.get("color"))})
    gifts = []
    for r in d.rows("SELECT * FROM t_itembox_user ORDER BY itembox_id"):
        kind = ("car" if (r.get("type_id"), r.get("category_id")) == CAR_GIFT else
                "paint" if (r.get("type_id"), r.get("category_id")) == PAINT_GIFT else "other")
        gifts.append({"id": r["itembox_id"], "kind": kind, "type": r.get("type_id"), "category": r.get("category_id"),
                      "item": r.get("gameitem_id"), "name": r.get("item_name") or "", "code": r.get("code") or "",
                      "paint": r.get("argument1") if kind == "paint" else None, "got": _day(r.get("create_date"))})
    return {"release": {0xF9: "1.00", 0xFA: "2.xx"}.get(struct.unpack_from(">I", raw, 0)[0], "other"),
            "in_use": riding, "cars": cars, "gifts": gifts,
            "max_gifts": _num(raw, spans, GIFTS_ROOM, GIFTS_MAX) or GIFTS_MAX}


def open_copy(path):
    """(bytes, number places of block 1, its database open in SQLite) of one copy of the save."""
    raw, spans = read_file(path)
    start, n, _ = db_block(raw)
    d = Db(raw[start:start + n])
    try:
        need = {"t_garage": {"garage_id", "car_code", "color", "name_EN", "carparameter"},
                "t_itembox_user": {"itembox_id", "create_date", "gameday", "status", "type_id", "category_id",
                                   "gameitem_id", "item_name", "argument1", "code"}}
        for table, cols in need.items():
            if not cols <= set(d.cols(table)):
                raise Fail("layout", "The save's %s is laid out in a way this tool does not know; nothing was changed"
                           % table)
    except sqlite3.Error as e:
        d.close()
        raise Fail("layout", "The save's database couldn't be read (%s); nothing was changed" % e)
    except Fail:
        d.close()
        raise
    return raw, spans, d


def game_cars(gt5, tid):
    """The cars the game gives, {label: "gift" | "used"}, and its coupon item (id, type, category), read from the
    save's db\\system.db with course_tracks.py's key (t_presentcar: every prize and coupon car; t_usedcar: the used car
    lots). Fail when that file can't be read."""
    try:
        import course_tracks as ct
    except ImportError:
        raise Fail("cars", "The list of the game's cars couldn't be read (course_tracks.py is missing)")
    try:
        sdb = ct.Save(os.path.join(str(gt5), "hdd0", "game"), title_id=tid).db()
    except ct.Fail as e:
        raise Fail("cars", "The list of the game's cars couldn't be read: %s" % e)
    except (OSError, ValueError, struct.error) as e:
        raise Fail("cars", "The list of the game's cars couldn't be read (%s)" % e)
    d = Db(sdb.sqlite)
    try:
        labels = {}
        for (lab,) in d.con.execute("SELECT DISTINCT carcode FROM t_presentcar"):
            if lab:
                labels[lab] = "gift"
        for (lab,) in d.con.execute("SELECT DISTINCT car_code FROM t_usedcar"):
            if lab:
                labels.setdefault(lab, "used")
        coupon = d.con.execute("SELECT gameitem_id, type_id, category_id FROM t_gameitem WHERE item_code = ?",
                               (COUPON_ITEM,)).fetchone()
    except sqlite3.Error as e:
        raise Fail("cars", "The list of the game's cars couldn't be read (%s)" % e)
    finally:
        d.close()
    if not labels:
        raise Fail("cars", "The game's list of cars in db\\system.db is empty: start GT Mode once, then try again")
    return labels, coupon


def cmd_garage(a):
    tid, game, _ = save_folders(a.gt5, a.title_id)
    raw, spans, d = open_copy(game)
    try:
        r = view(raw, spans, d)
    finally:
        d.close()
    r["title_id"] = tid
    lines = ["%s: %d car(s) in the garage, %d gift(s) waiting" % (tid, len(r["cars"]), len(r["gifts"]))]
    for c in r["cars"]:
        lines.append("  car %-5s %-44s colour %-3s%s%s" % (c["id"], c["name"], c["colour"],
                     "  (the car you drive)" if c["in_use"] else "", "" if c["data_ok"] else "  (its data is not as expected)"))
    for g in r["gifts"]:
        what = {"car": "car coupon: %s" % g["code"], "paint": "paint item: %s" % g["name"]}.get(
            g["kind"], "gift %s/%s %s" % (g["type"], g["category"], g["name"]))
        lines.append("  gift %-4s %s" % (g["id"], what))
    return r, "\n".join(lines)


def cmd_cars(a):
    tid, _, _ = save_folders(a.gt5, a.title_id)
    labels, coupon = game_cars(a.gt5, tid)
    cars = [{"label": k, "from": v} for k, v in sorted(labels.items())]
    r = {"title_id": tid, "cars": cars, "coupon": bool(coupon)}
    return r, "%d cars the game gives:\n%s" % (len(cars), "\n".join("  " + c["label"] for c in cars))


def edit(a, change, said):
    """Back the whole save up, then change the game's copy and the -BKUP copy (2.xx) of the save with
    change(d, raw, spans, own): it changes the open database d, or raises Fail when it can't be done on that copy.
    The game's copy must take the change; a -BKUP copy that can't is left as it is (and said so)."""
    import save_backup
    if save_backup.game_running() and not a.force:
        raise Fail("game", "Close the game first: it keeps the save in memory and writes it back")
    tid, game, bkup = save_folders(a.gt5, a.title_id)
    out = {}
    for path, own in ((game, True), (bkup, False)):
        if path is None:
            continue
        try:
            raw, spans, d = open_copy(path)
        except Fail:
            if own:
                raise
            out[path] = None
            continue
        try:
            info = change(d, raw, spans, own)
            data = with_db(raw, d.done())
        except sqlite3.Error as e:
            if own:
                raise Fail("layout", "The save's database couldn't be changed (%s); nothing was changed" % e)
            out[path] = None
            continue
        except Fail:
            if own:
                raise
            out[path] = None
            continue
        finally:
            d.close()
        parse(data)       # the new bytes read back as a save: block 1 as it was, the sizes agree
        db_block(data)
        out[path] = (data, info)
    r = {"title_id": tid, "backup": "", "second_copy": "none" if bkup is None else "changed"}
    try:
        made = save_backup.backup(a.gt5, "before the save was edited", True)
    except save_backup.Fail as e:
        raise Fail("backup", "The save couldn't be backed up first (%s); nothing was changed" % e.text)
    r["backup"] = made["name"]
    write_file(game, out[game][0])
    if bkup is not None:
        if out.get(bkup) is None:
            r["second_copy"] = "left"
        else:
            write_file(bkup, out[bkup][0])
    r.update(out[game][1])
    text = said(out[game][1]) + " The save as it was is in %s (GT5\\save_backups)." % made["name"]
    if r["second_copy"] == "left":
        text += " The game's second copy of the save (-BKUP) was different and was left as it was."
    return r, text


def _gifts_room(d, raw, spans, n):
    have = d.con.execute("SELECT COUNT(*) FROM t_itembox_user").fetchone()[0]
    room = _num(raw, spans, GIFTS_ROOM, GIFTS_MAX) or GIFTS_MAX
    if have + n > room:
        raise Fail("full", "Gifts has room for %d and holds %d already" % (room, have))


def _insert(d, row):
    cols = [c for c in d.cols("t_itembox_user") if c in row]
    d.con.execute("INSERT INTO t_itembox_user (%s) VALUES (%s)" % (", ".join(cols), ", ".join("?" * len(cols))),
                  [row[c] for c in cols])
    return d.con.execute("SELECT last_insert_rowid()").fetchone()[0]


def cmd_add_car(a):
    label = (a.label or "").strip()
    n = 1 if a.count is None else a.count
    if not label:
        raise Fail("nothing", "Name the car with --label (the list: save_edit.py cars)")
    if not 1 <= n <= MAX_ADD_CARS:
        raise Fail("range", "count has to be between 1 and %d" % MAX_ADD_CARS)
    tid, _, _ = save_folders(a.gt5, a.title_id)
    labels, coupon = game_cars(a.gt5, tid)
    if label not in labels:
        raise Fail("label", "%s is not a car this game gives (the list: save_edit.py cars); nothing was changed" % label)
    if not coupon or tuple(coupon[1:]) != CAR_GIFT:
        raise Fail("layout", "The game's Special Car Coupon is not where it was expected; nothing was changed")

    def change(d, raw, spans, own):
        _gifts_room(d, raw, spans, n)
        now = int(time.time()) + JD_1970
        day = _num(raw, spans, GAMEDAY, 0) or 0
        ids = []
        for _ in range(n):
            ids.append(_insert(d, {"create_date": now, "gameday": day, "status": 1, "type_id": CAR_GIFT[0],
                                   "category_id": CAR_GIFT[1], "gameitem_id": coupon[0], "exp_threshold": 0,
                                   "item_name": "", "argument1": 0, "argument2": 0, "argument3": 0, "argument4": 0,
                                   "code": label, "blob": ""}))
        return {"label": label, "count": n, "gifts": ids}

    return edit(a, change, lambda i: "Saved: %d Special Car Coupon(s) for %s in Gifts. Open them in GT Mode (Gifts) "
                                     "and the game puts the car in your garage." % (i["count"], i["label"]))


def cmd_remove_car(a):
    if a.id is None:
        raise Fail("nothing", "Name the car with --id (its number in save_edit.py garage)")
    first = {}

    def change(d, raw, spans, own):
        rows = d.rows("SELECT garage_id, car_code, obtained_date, name_EN FROM t_garage WHERE garage_id = ?", (a.id,))
        if not rows:
            raise Fail("id", "There's no car %d in the garage; nothing was changed" % a.id)
        row = rows[0]
        if own:
            first.update(row)
        elif row != first:
            raise Fail("id", "the second copy has another car there")
        if a.id == _num(raw, spans, RIDING, -1):
            raise Fail("in_use", "Car %d is the car you drive: pick another car in the game first; nothing was changed"
                       % a.id)
        if a.id == _num(raw, spans, FRIEND, -1):
            raise Fail("in_use", "Car %d is the car you lend to your friends online: pick another one in the game "
                       "first; nothing was changed" % a.id)
        if d.con.execute("SELECT COUNT(*) FROM t_garage").fetchone()[0] <= 1:
            raise Fail("last", "That is the last car in the garage; nothing was changed")
        d.con.execute("DELETE FROM t_garage WHERE garage_id = ?", (a.id,))
        return {"removed": a.id, "name": row.get("name_EN") or ""}

    return edit(a, change, lambda i: "Saved: car %d (%s) is no longer in the garage." % (i["removed"], i["name"]))


def _gift(d, gid):
    rows = d.rows("SELECT * FROM t_itembox_user WHERE itembox_id = ?", (gid,))
    return rows[0] if rows else None


def cmd_add_paint(a):
    if a.gift is None:
        raise Fail("nothing", "Name the paint item with --gift (its number in save_edit.py garage)")
    n = 1 if a.count is None else a.count
    if not 1 <= n <= MAX_ADD_PAINT:
        raise Fail("range", "count has to be between 1 and %d" % MAX_ADD_PAINT)
    first = {}

    def change(d, raw, spans, own):
        g = _gift(d, a.gift)
        if g is None or (g.get("type_id"), g.get("category_id")) != PAINT_GIFT:
            raise Fail("id", "Gift %d is not a paint item; nothing was changed" % a.gift)
        same = {k: v for k, v in g.items() if k not in ("itembox_id", "create_date")}
        if own:
            first.update(same)
        elif same != first:
            raise Fail("id", "the second copy has another gift there")
        if g.get("presentbox_itembox_id") is not None:
            raise Fail("id", "Gift %d came from the game's online gifts; only copies of paint items of your own can be "
                       "made; nothing was changed" % a.gift)
        _gifts_room(d, raw, spans, n)
        now = int(time.time()) + JD_1970
        ids = []
        for _ in range(n):
            row = dict(same)
            row["create_date"] = now
            ids.append(_insert(d, row))
        return {"paint": g.get("item_name") or "", "count": n, "gifts": ids}

    return edit(a, change, lambda i: "Saved: %d more paint item(s) %s in Gifts." % (i["count"], i["paint"]))


def cmd_remove_gift(a):
    if a.id is None:
        raise Fail("nothing", "Name the gift with --id (its number in save_edit.py garage)")
    first = {}

    def change(d, raw, spans, own):
        g = _gift(d, a.id)
        if g is None:
            raise Fail("id", "There's no gift %d; nothing was changed" % a.id)
        if (g.get("type_id"), g.get("category_id")) not in (CAR_GIFT, PAINT_GIFT):
            raise Fail("kind", "Gift %d is not a car coupon or a paint item; it is left to the game" % a.id)
        if own:
            first.update(g)
        elif g != first:
            raise Fail("id", "the second copy has another gift there")
        d.con.execute("DELETE FROM t_itembox_user WHERE itembox_id = ?", (a.id,))
        return {"removed": a.id, "name": g.get("code") if (g.get("type_id"), g.get("category_id")) == CAR_GIFT
                else g.get("item_name") or ""}

    return edit(a, change, lambda i: "Saved: gift %d (%s) is no longer in Gifts." % (i["removed"], i["name"]))


COMMANDS = {"show": cmd_show, "set": cmd_set, "garage": cmd_garage, "cars": cmd_cars, "add-car": cmd_add_car,
            "remove-car": cmd_remove_car, "add-paint": cmd_add_paint, "remove-gift": cmd_remove_gift}


def main():
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    ap.add_argument("what", choices=sorted(COMMANDS))
    ap.add_argument("--credits", type=int)
    ap.add_argument("--aspec-level", type=int)
    ap.add_argument("--bspec-level", type=int)
    ap.add_argument("--aspec-exp", type=int)
    ap.add_argument("--bspec-exp", type=int)
    ap.add_argument("--label")
    ap.add_argument("--id", type=int)
    ap.add_argument("--gift", type=int)
    ap.add_argument("--count", type=int)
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
        r, text = COMMANDS[a.what](a)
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
