#!/usr/bin/env python3
r"""List, share and edit the tracks made in GT5's Course Maker.

Run it with the install's own Python, from the GT5 folder:

    ..\venv\Scripts\python.exe scripts\course_tracks.py list
    ..\venv\Scripts\python.exe scripts\course_tracks.py export 1 my_track.zip
    ..\venv\Scripts\python.exe scripts\course_tracks.py import my_track.zip
    ..\venv\Scripts\python.exe scripts\course_tracks.py set-title 1 "Sunday Loop"
    ..\venv\Scripts\python.exe scripts\course_tracks.py read 1 track.json
    ..\venv\Scripts\python.exe scripts\course_tracks.py write 1 track.json

Commands:
  list [SAVE]          Print the tracks as JSON: slot, title, author, length (metres), corners, file,
                       thumbnails, in_list (true when the game's track list has it).
  export SLOT ZIP      Pack one track into a zip: course.pwy, thumb_M.png, thumb_L.png, course.json.
  import ZIP           Put a shared track into the next free slot and add it to the game's track list.
                       system.db is copied to db\system.db.backup-<date>-<time> first.
  set-title SLOT TEXT  Rename a track (the file and the track list).
  read SLOT JSON       Write the whole track (road points, sections, settings) to a JSON file.
  write SLOT JSON      Put a JSON file from "read" (edited) back into that slot.

Options:
  --save DIR       The save folder: hdd0, hdd0\game, hdd0\game\<title id> or its USRDIR.
                   Default: this install's hdd0\game.
  --title-id ID    Which game folder to use when the save has more than one (e.g. BCES00569).
  --eboot FILE     Take the save key from this EBOOT.elf. Needed for releases whose key is not built in.
  --no-favorite    import: do not mark the track as a favourite. The game marks a track it saves as a
                   favourite, and Arcade only offers favourites, so import does the same by default.
  --genre NAME     import: the track's theme name in the list (normally found by itself).
  --force          Change the save even though gt5.exe is running.

Close the game before import, set-title or write: the game keeps the track list in memory and
writes it back on its own.

How the files work (found in the game's own code):
  * Everything under the save's USRDIR (the game calls it /APP_DATA) is XORed with a repeating
    key stream made from a key string and four numbers built into the EBOOT. The European release
    (BCES00569) and the Asian one (BCAS20108) are built in; other releases need --eboot.
  * course\courseNNNN.pwy is a small archive around the track: the road as rows of 5 points
    (verge, edge, centre, edge, verge), the straights and corners, the scenery zones and the
    Course Maker settings.
  * course\M and course\L hold the two thumbnails (192x108 and 384x216 PNG).
  * db\system.db is a 512-byte header followed by an SQLite database; the track list is the table
    t_course_files. The header says how many bytes of SQLite follow; the rest of the file is zeros.
"""
import argparse
import calendar
import datetime
import json
import math
import os
import re
import shutil
import sqlite3
import struct
import subprocess
import sys
import tempfile
import time
import zipfile

HERE = os.path.dirname(os.path.abspath(__file__))
DEFAULT_SAVE = os.path.normpath(os.path.join(HERE, "..", "hdd0", "game"))
M32 = 0xFFFFFFFF


class Fail(Exception):
    """A plain message for the player; the command stops and nothing more is written."""


# ------------------------------------------------------------------ save key and cipher
# Key string and four numbers per release, as the EBOOT sets them up for /APP_DATA.
BUILT_IN_KEYS = {
    "BCES00569": ("KALAHARI-37863889", (0x2DEE26A7, 0x412D99F5, 0x883C94E9, 0x0F1A7069)),   # Europe 1.00-2.17
    "BCAS20108": ("TAKLAMAKAN-63706075", (0x93783D89, 0x33D56FB5, 0xE7701B43, 0x6032AD93)),  # Asia
}
TABLE_LENGTHS = (17, 19, 23, 29)
TABLE_MASKS = (0x1FFFF, 0x7FFFF, 0x7FFFFF, 0x1FFFFFFF)


def _crc_table():
    table = []
    for i in range(256):
        c = i << 24
        for _ in range(8):
            c = ((c << 1) ^ 0x04C11DB7) & M32 if c & 0x80000000 else (c << 1) & M32
        table.append(c)
    return table


_CRC = _crc_table()


def _crc(c, data):
    for b in data:
        c = ((c << 8) & M32) ^ _CRC[(c >> 24) ^ b]
    return c


def _mulx(x, poly):
    for _ in range(32):
        top = x & 0x80000000
        x = (x << 1) & M32
        if top:
            x ^= poly
    return x


_STREAMS = {}


def key_stream(key):
    """One period (17*19*23*29 bytes) of the key stream for this key."""
    k = (key[0], tuple(key[1]))
    if k not in _STREAMS:
        h = (~_crc(0, key[0].encode("ascii"))) & M32
        tables = []
        for word, mask, n in zip(key[1], TABLE_MASKS, TABLE_LENGTHS):
            h = (~_mulx(h, word)) & M32
            x, t = h & mask, []
            for _ in range(n):  # low byte out, then turn the n-bit value right by 8
                t.append(x & 0xFF)
                x = ((x & 0xFF) << (n - 8)) | (x >> 8)
            tables.append(t)
        t17, t19, t23, t29 = tables
        _STREAMS[k] = bytes(t17[p % 17] ^ t19[p % 19] ^ t23[p % 23] ^ t29[p % 29]
                            for p in range(17 * 19 * 23 * 29))
    return _STREAMS[k]


def xcrypt(data, offset, key):
    """Encrypt or decrypt (the same XOR). offset = where data starts in the file."""
    n = len(data)
    if not n:
        return b""
    ks = key_stream(key)
    start = offset % len(ks)
    stream = (ks * ((start + n) // len(ks) + 1))[start:start + n]
    return (int.from_bytes(data, "big") ^ int.from_bytes(stream, "big")).to_bytes(n, "big")


def key_from_eboot(path):
    """Read the save key and the title id from a decrypted EBOOT.elf. The EBOOT has a small table
    {key*, "XXXX-00000", "XXXX00000", "GT.VOL", ...}; it is found through the "GT.VOL" string."""
    try:
        d = open(path, "rb").read()
    except OSError as e:
        raise Fail("Cannot read %s (%s)." % (path, e.strerror))
    if d[:4] != b"\x7fELF" or d[4] != 2:
        raise Fail("%s is not a decrypted EBOOT.elf." % path)
    phoff = struct.unpack(">Q", d[0x20:0x28])[0]
    size, count = struct.unpack(">HH", d[0x36:0x3A])
    segs = []
    for i in range(count):
        t, _, off, va, _, fs, _ = struct.unpack(">IIQQQQQ", d[phoff + i * size:phoff + i * size + 48])
        if t == 1:
            segs.append((va, off, fs))

    def rd(a, k):
        for va, off, fs in segs:
            if va <= a and a + k <= va + fs:
                return d[off + a - va:off + a - va + k]

    def va_of(o):
        for va, off, fs in segs:
            if off <= o < off + fs:
                return va + o - off

    def cstr(a, k=64):
        b = rd(a, k)
        return b.split(b"\0")[0].decode("ascii", "replace") if b else ""

    i = d.find(b"\0GT.VOL\0")
    while i >= 0:
        va = va_of(i + 1)
        if va is not None:
            pat = struct.pack(">I", va)
            j = d.find(pat)
            while j >= 0:
                vj = va_of(j)
                if j % 4 == 0 and vj is not None:
                    kp, _, tp = struct.unpack(">III", rd(vj - 12, 12) or b"\0" * 12)
                    ko = rd(kp, 8)
                    if ko:
                        sp, wp = struct.unpack(">II", ko)
                        s, w = cstr(sp), rd(wp, 16)
                        if s and w and re.fullmatch(r"[A-Z]+-\d+", s):
                            tid = cstr(tp, 16)
                            return (s, struct.unpack(">4I", w)), (tid if re.fullmatch(r"[A-Z]{4}\d{5}", tid) else None)
                j = d.find(pat, j + 1)
        i = d.find(b"\0GT.VOL\0", i + 1)
    raise Fail("No save key found in %s. Is it a GT5 EBOOT.elf?" % path)


# ------------------------------------------------------------------ the track file (.pwy)
PATHWAY_MAGIC = 0x35595750   # '5YWP'
GENPARAM_MAGIC = 0x35504743  # '5PGC'
NEWEST_VERSION = 0x00050000  # the game refuses tracks newer than this


def unpack_time(v):
    """The game's packed date: years since 1970 (6 bits), month 4, day 5, hour 5, minute 6, second 6."""
    return {"raw": v, "year": 1970 + (v >> 26), "month": (v >> 22) & 15, "day": (v >> 17) & 31,
            "hour": (v >> 12) & 31, "minute": (v >> 6) & 63, "second": v & 63}


def pack_time(t):
    if isinstance(t, int):
        return t & M32
    if "year" in t:
        return (((t["year"] - 1970) & 63) << 26 | (t["month"] & 15) << 22 | (t["day"] & 31) << 17 |
                (t["hour"] & 31) << 12 | (t["minute"] & 63) << 6 | (t["second"] & 63))
    return t["raw"] & M32


def unframe(plain):
    """The archive around the track: 0x0E, u32 size, two tag bytes, u32 n, n bytes of track, end byte."""
    if len(plain) < 12 or plain[0] != 0x0E:
        raise ValueError("not a track archive")
    if struct.unpack_from(">I", plain, 1)[0] != len(plain) - 1:
        raise ValueError("the archive size does not match the file")
    n = struct.unpack_from(">I", plain, 7)[0]
    payload = plain[11:11 + n]
    if len(payload) != n:
        raise ValueError("the track data runs past the end of the file")
    return payload, {"tag": plain[5], "sub": plain[6], "tail": plain[11 + n:].hex()}


def frame(payload, fr=None):
    fr = fr or {"tag": 0x0A, "sub": 0x06, "tail": "00"}
    body = bytes([fr["tag"] & 0xFF, fr["sub"] & 0xFF]) + struct.pack(">I", len(payload)) + payload + bytes.fromhex(fr["tail"])
    return b"\x0e" + struct.pack(">I", len(body) + 4) + body


class _Reader:
    def __init__(self, b):
        self.b, self.o = b, 0

    def u32(self):
        v = struct.unpack_from(">I", self.b, self.o)[0]
        self.o += 4
        return v

    def u64(self):
        v = struct.unpack_from(">Q", self.b, self.o)[0]
        self.o += 8
        return v

    def f32(self, n=None):
        if n is None:
            v = struct.unpack_from(">f", self.b, self.o)[0]
            self.o += 4
            return v
        v = list(struct.unpack_from(">%df" % n, self.b, self.o))
        self.o += 4 * n
        return v

    def count(self, item_size):
        n = self.u32()
        if n * item_size > len(self.b) - self.o:
            raise ValueError("a list count runs past the end of the track")
        return n

    def text(self):
        n = self.count(1)
        s = self.b[self.o:self.o + n]
        self.o += n + ((-n) & 3)
        return s.decode("utf-8", "surrogateescape")


def parse_pathway(buf):
    r = _Reader(buf)
    pw = {"magic": r.u32()}
    if pw["magic"] != PATHWAY_MAGIC:
        raise ValueError("this is not a Course Maker track")
    pw["version"] = r.u32()
    pw["flags"] = r.u32()                                # bit 0: the track is a closed loop
    pw["template_course_code"] = "0x%016X" % r.u64()     # the scenery the track was made in
    pw["length"] = r.f32()
    pw["title"] = r.text()
    pw["author"] = r.text()
    pw["unknown_dc"] = r.u32()
    pw["datetime"] = unpack_time(r.u32())                # race start date and time
    pw["start_distance"] = r.f32()
    pw["goal_distance"] = r.f32()
    pw["cross_sections"] = [r.f32(15) for _ in range(r.count(60))]   # 5 points (x, y, z) per row; [2] = centre
    pw["segments"] = [dict(zip(("points", "start_index", "radius"), (r.u32(), r.u32(), r.f32())))
                      for _ in range(r.count(12))]       # radius 0 = straight
    pw["vec94"] = [r.f32(4) for _ in range(r.count(16))]
    n = r.count(4)
    pw["section_boundaries"] = r.f32(n) if n else []
    pw["zones"] = [dict(zip(("kind", "start", "end"), (r.u32(), r.f32(), r.f32())))
                   for _ in range(r.count(12))]
    m = r.u32()
    if m == 0:
        pw["generate_param"] = None
    elif m != GENPARAM_MAGIC:
        raise ValueError("the Course Maker settings in this track are damaged")
    else:
        gp = {"magic": m, "version": r.u32(), "kind": r.u32(), "seed": r.u32(), "lengthType": r.u32(),
              "lengthy": r.f32(), "useRandomSeed": r.u32(), "weather": r.u32(),
              "startDateTime": unpack_time(r.u32())}
        gp["sections"] = [dict(zip(("width", "curvy", "sharpness", "bank_angularity"), r.f32(4)))
                          for _ in range(r.count(16))]
        pw["generate_param"] = gp
    rest = buf[r.o:]
    if rest.strip(b"\0"):
        pw["payload_tail"] = rest.hex()
    return pw


def _pad4(n):
    return n + ((-n) & 3)


def game_buffer_size(pw):
    """The buffer size the game itself uses when it saves a track (the end is zero-filled)."""
    t = len(pw["title"].encode("utf-8", "surrogateescape"))
    a = len(pw["author"].encode("utf-8", "surrogateescape"))
    gp = pw.get("generate_param")
    gps = ((0x28 + 16 * len(gp["sections"])) & ~7) if gp else 0
    return (4 * len(pw["section_boundaries"]) + 0xE8 + 12 * len(pw["segments"]) + _pad4(t) + 4 + gps +
            _pad4(a) + 60 * len(pw["cross_sections"]) + 16 * len(pw["vec94"]) + 20 * len(pw["zones"]) + 0xC)


def build_pathway(pw):
    out = bytearray()

    def u32(v):
        out.extend(struct.pack(">I", int(v) & M32))

    def f32(v):
        out.extend(struct.pack(">f", float(v)))

    def text(s):
        b = s.encode("utf-8", "surrogateescape")
        u32(len(b))
        out.extend(b + b"\0" * ((-len(b)) & 3))

    u32(pw.get("magic", PATHWAY_MAGIC))
    u32(pw.get("version", NEWEST_VERSION))
    u32(pw["flags"])
    out.extend(struct.pack(">Q", int(pw["template_course_code"], 0)))
    f32(pw["length"])
    text(pw["title"])
    text(pw["author"])
    u32(pw["unknown_dc"])
    u32(pack_time(pw["datetime"]))
    f32(pw["start_distance"])
    f32(pw["goal_distance"])
    u32(len(pw["cross_sections"]))
    for row in pw["cross_sections"]:
        if len(row) != 15:
            raise ValueError("every cross_sections row needs 15 numbers (5 points x, y, z)")
        for v in row:
            f32(v)
    u32(len(pw["segments"]))
    for s in pw["segments"]:
        u32(s["points"])
        u32(s["start_index"])
        f32(s["radius"])
    u32(len(pw["vec94"]))
    for q in pw["vec94"]:
        if len(q) != 4:
            raise ValueError("every vec94 entry needs 4 numbers")
        for v in q:
            f32(v)
    u32(len(pw["section_boundaries"]))
    for v in pw["section_boundaries"]:
        f32(v)
    u32(len(pw["zones"]))
    for z in pw["zones"]:
        u32(int(z["kind"]) & 0xFF)
        f32(z["start"])
        f32(z["end"])
    gp = pw.get("generate_param")
    if not gp:
        u32(0)
    else:
        u32(gp.get("magic", GENPARAM_MAGIC))
        u32(gp.get("version", NEWEST_VERSION))
        u32(gp["kind"])
        u32(gp["seed"])
        u32(gp["lengthType"])
        f32(gp["lengthy"])
        u32(int(gp["useRandomSeed"]) & 0xFF)
        u32(gp["weather"])
        u32(pack_time(gp["startDateTime"]))
        u32(len(gp["sections"]))
        for s in gp["sections"]:
            f32(s["width"])
            f32(s["curvy"])
            f32(s["sharpness"])
            f32(s["bank_angularity"])
    if "payload_tail" in pw:
        out.extend(bytes.fromhex(pw["payload_tail"]))
    size = max(game_buffer_size(pw), len(out))
    return bytes(out) + b"\0" * (size - len(out))


def check_pathway(pw):
    """Refuse tracks the game would not load or that point outside their own road."""
    if pw.get("version", 0) > NEWEST_VERSION:
        raise ValueError("the track was made by a newer version of the game")
    rows = len(pw["cross_sections"])
    if rows < 2:
        raise ValueError("the track has no road")
    for s in pw["segments"]:
        if s["start_index"] + s["points"] > rows:
            raise ValueError("a straight or corner points past the end of the road")
    for v in pw["cross_sections"]:
        if not all(math.isfinite(x) for x in v):
            raise ValueError("the road has a point that is not a number")


def f32r(v):
    return struct.unpack(">f", struct.pack(">f", v))[0]


def list_values(pw):
    """What the game's track list shows: length, height difference, longest straight, corners."""
    c = [r[6:9] for r in pw["cross_sections"]]
    run = [0.0]
    for i in range(len(c) - 1):
        run.append(run[-1] + math.dist(c[i], c[i + 1]))
    ys = [p[1] for p in c] or [0.0]
    straights = [run[min(s["start_index"] + s["points"] - 1, len(c) - 1)] - run[min(s["start_index"], len(c) - 1)]
                 for s in pw["segments"] if s["radius"] == 0.0] if c else []
    gp = pw.get("generate_param") or {}
    return {"length": f32r(pw["length"]), "elevation": f32r(max(ys) - min(ys)),
            "straight": f32r(max(straights) if straights else 0.0),
            "corner": sum(1 for s in pw["segments"] if s["radius"] != 0.0),
            "weather": int(gp.get("weather", 0))}


def decode_track(raw, key):
    """Encrypted or plain .pwy bytes -> (frame, pathway)."""
    plain = raw if raw[:1] == b"\x0e" else xcrypt(raw, 0, key)
    payload, fr = unframe(plain)
    pw = parse_pathway(payload)
    return fr, pw


def encode_track(fr, pw, key):
    return xcrypt(frame(build_pathway(pw), fr), 0, key)


# ------------------------------------------------------------------ system.db
DB_HEADER = 0x200
JD_SECONDS_AT_1970 = 210866760000   # the track list keeps times as Julian day x 86400


def db_time_now():
    return int(time.time()) + JD_SECONDS_AT_1970


def db_time_from_packed(t):
    t = unpack_time(pack_time(t))
    try:
        return calendar.timegm((t["year"], t["month"], t["day"], t["hour"], t["minute"], t["second"])) + JD_SECONDS_AT_1970
    except (ValueError, OverflowError):
        return JD_SECONDS_AT_1970


class SystemDb:
    def __init__(self, path, key):
        self.path, self.key = path, key
        try:
            self.raw = open(path, "rb").read()
        except OSError:
            raise Fail("The save has no db\\system.db yet. Start the game once with this save, then try again.")
        head = xcrypt(self.raw[:DB_HEADER], 0, key)
        if head[:8] != b"PDIPREAL":
            raise Fail("The save key does not open this save's system.db (another release's save?).")
        self.head = head
        self.capacity = struct.unpack_from(">I", head, 0x0C)[0]
        used = struct.unpack_from(">I", head, 0x14)[0]
        if len(self.raw) < DB_HEADER + used or used > self.capacity or used % 512:
            raise Fail("system.db is laid out in a way this tool does not know; nothing was changed.")
        self.sqlite = xcrypt(self.raw[DB_HEADER:DB_HEADER + used], DB_HEADER, key)
        if self.sqlite[:16] != b"SQLite format 3\0":
            raise Fail("system.db does not open with this save key; nothing was changed.")

    def _copy(self):
        tmp = tempfile.mkdtemp(prefix="gt5_tracks_")
        p = os.path.join(tmp, "system.sqlite")
        with open(p, "wb") as f:
            f.write(self.sqlite)
        return tmp, p

    def rows(self):
        tmp, p = self._copy()
        try:
            con = sqlite3.connect(p)
            try:
                cur = con.execute("SELECT * FROM t_course_files ORDER BY id")
                cols = [c[0] for c in cur.description]
                return [dict(zip(cols, r)) for r in cur.fetchall()]
            except sqlite3.OperationalError:
                return []
            finally:
                con.close()
        finally:
            shutil.rmtree(tmp, ignore_errors=True)

    def change(self, fn):
        """Run fn(connection) on a copy, check it, and keep the new SQLite bytes (not yet saved)."""
        tmp, p = self._copy()
        try:
            con = sqlite3.connect(p)
            try:
                fn(con)
                con.commit()
                ok = con.execute("PRAGMA integrity_check").fetchone()[0]
            finally:
                con.close()
            if ok != "ok":
                raise Fail("The changed track list failed SQLite's own check; nothing was changed.")
            with open(p, "rb") as f:
                new = f.read()
        finally:
            shutil.rmtree(tmp, ignore_errors=True)
        if len(new) > self.capacity or len(new) % 512:
            raise Fail("The game's database is full; nothing was changed.")
        self.sqlite = new

    def save(self, stamp):
        backup = "%s.backup-%s" % (self.path, stamp)
        shutil.copy2(self.path, backup)
        head = bytearray(self.head)
        struct.pack_into(">I", head, 0x14, len(self.sqlite))
        body = xcrypt(bytes(head) + self.sqlite, 0, self.key)
        out = body + self.raw[len(body):]
        if len(out) < DB_HEADER + self.capacity:
            out += b"\0" * (DB_HEADER + self.capacity - len(out))
        write_file(self.path, out)
        return backup


# ------------------------------------------------------------------ the save folder
class Save:
    def __init__(self, folder, title_id=None, eboot=None):
        folder = os.path.abspath(folder or DEFAULT_SAVE)
        if not os.path.isdir(folder):
            raise Fail("There is no save folder at %s." % folder)
        ekey = etid = None
        if eboot:
            ekey, etid = key_from_eboot(eboot)
        cands = []
        if os.path.basename(folder).upper() == "USRDIR":
            cands = [folder]
        elif os.path.isdir(os.path.join(folder, "USRDIR")):
            cands = [os.path.join(folder, "USRDIR")]
        else:
            base = os.path.join(folder, "game") if os.path.isdir(os.path.join(folder, "game")) else folder
            for name in sorted(os.listdir(base)):
                u = os.path.join(base, name, "USRDIR")
                if re.fullmatch(r"[A-Z]{4}\d{5}", name) and (os.path.isfile(os.path.join(u, "db", "system.db"))
                                                             or os.path.isdir(os.path.join(u, "course"))):
                    cands.append(u)
        want = title_id or etid
        if want:
            cands = [u for u in cands if os.path.basename(os.path.dirname(u)) == want] or cands
        if not cands:
            raise Fail("No GT5 save found in %s." % folder)
        if len(cands) > 1:
            ids = ", ".join(os.path.basename(os.path.dirname(u)) for u in cands)
            raise Fail("This save has more than one GT5 game folder (%s). Pick one with --title-id." % ids)
        self.usrdir = cands[0]
        self.title_id = os.path.basename(os.path.dirname(self.usrdir))
        if eboot:
            if etid and etid != self.title_id:
                raise Fail("That EBOOT.elf is for %s but the save folder is %s." % (etid, self.title_id))
            self.key = ekey
        elif self.title_id in BUILT_IN_KEYS:
            self.key = BUILT_IN_KEYS[self.title_id]
        else:
            # Other releases (the American one, for example): the install's own decrypted EBOOT.elf
            # (GT5\input, next to this scripts folder) holds the key.
            own = os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(__file__))), "input", "EBOOT.elf")
            okey = None
            if os.path.isfile(own):
                try:
                    okey, otid = key_from_eboot(own)
                except Fail:
                    okey, otid = None, None
                if otid and otid != self.title_id:
                    okey = None
            if okey is None:
                raise Fail("The save key for %s is not built in. Run again with --eboot and that release's "
                           "EBOOT.elf (the decrypted one in the GT5\\input folder)." % self.title_id)
            self.key = okey
        self._db = None

    def db(self):
        if self._db is None:
            self._db = SystemDb(os.path.join(self.usrdir, "db", "system.db"), self.key)
        return self._db

    def track_path(self, slot):
        return os.path.join(self.usrdir, "course", "course%04d.pwy" % slot)

    def thumb_path(self, slot, size):
        return os.path.join(self.usrdir, "course", size, "course%04d.png" % slot)

    @staticmethod
    def game_names(slot):
        n = "course%04d" % slot
        return ("/APP_DATA/course/%s.pwy" % n, "/APP_DATA_RAW/course/M/%s.png" % n,
                "/APP_DATA_RAW/course/L/%s.png" % n)

    def row_for(self, slot, rows=None):
        name = self.game_names(slot)[0]
        for r in (self.db().rows() if rows is None else rows):
            if r.get("filename") == name:
                return r
        return None

    def read_track(self, slot):
        p = self.track_path(slot)
        try:
            raw = open(p, "rb").read()
        except OSError:
            raise Fail("There is no track in slot %d." % slot)
        try:
            return decode_track(raw, self.key)
        except (ValueError, struct.error) as e:
            raise Fail("The track in slot %d cannot be read: %s." % (slot, e))


def slot_of_name(name):
    m = re.search(r"course(\d+)\.pwy$", name or "")
    return int(m.group(1)) if m else None


def parse_slot(text):
    m = re.fullmatch(r"(?:course)?0*(\d{1,4})(?:\.pwy)?", str(text).strip(), re.I)
    if not m or int(m.group(1)) < 1:
        raise Fail("A slot is a track number such as 1 or course0001.")
    return int(m.group(1))


def stamp_now():
    return datetime.datetime.now().strftime("%Y%m%d-%H%M%S")


def write_file(path, data):
    """Write through a temporary file so a cut-off write never leaves half a file."""
    os.makedirs(os.path.dirname(path), exist_ok=True)
    tmp = path + ".writing"
    with open(tmp, "wb") as f:
        f.write(data)
        f.flush()
        os.fsync(f.fileno())
    os.replace(tmp, path)


def game_running():
    try:
        if os.name == "nt":
            out = subprocess.run(["tasklist", "/FI", "IMAGENAME eq gt5.exe", "/FO", "CSV", "/NH"],
                                 capture_output=True, text=True, timeout=30).stdout
            return "gt5.exe" in out.lower()
        return subprocess.run(["pgrep", "-x", "gt5"], capture_output=True, timeout=30).returncode == 0
    except (OSError, subprocess.SubprocessError):
        return False


def must_not_run(args):
    if not args.force and game_running():
        raise Fail("GT5 is running. Close it first: the game keeps the track list in memory and would "
                   "write over this change.")


# ------------------------------------------------------------------ commands
def cmd_list(args):
    save = Save(args.dir or args.save, args.title_id, args.eboot)
    try:
        rows = save.db().rows()
    except Fail:
        rows = []
    seen, out = set(), []
    for r in rows:
        slot = slot_of_name(r.get("filename"))
        if slot is None or slot in seen:
            continue
        seen.add(slot)
        out.append(track_entry(save, slot, r))
    cdir = os.path.join(save.usrdir, "course")
    if os.path.isdir(cdir):
        for name in sorted(os.listdir(cdir)):
            slot = slot_of_name(name) if name.endswith(".pwy") else None
            if slot is not None and slot not in seen:
                seen.add(slot)
                out.append(track_entry(save, slot, None))
    out.sort(key=lambda e: e["slot"])
    json.dump({"save": save.usrdir, "title_id": save.title_id, "tracks": out}, sys.stdout, indent=1,
              ensure_ascii=False)
    sys.stdout.write("\n")


def track_entry(save, slot, row):
    e = {"slot": slot, "title": None, "author": None, "length": None, "corners": None,
         "file": save.track_path(slot), "file_exists": os.path.isfile(save.track_path(slot)),
         "thumbnails": {s: (save.thumb_path(slot, s) if os.path.isfile(save.thumb_path(slot, s)) else None)
                        for s in ("M", "L")},
         "in_list": row is not None}
    if row is not None:
        e.update(title=row.get("title"), author=row.get("author"), length=row.get("length"),
                 corners=row.get("corner"), genre=row.get("genre"), favorite=bool(row.get("favorite")))
        e["scenery"] = SCENERY_NAMES.get(row.get("genre"))
    if e["file_exists"]:
        try:
            _, pw = save.read_track(slot)
            v = list_values(pw)
            if row is None:
                e.update(title=pw["title"], author=pw["author"], length=v["length"], corners=v["corner"])
                e["scenery"] = SCENERY_NAMES.get(KNOWN_GENRES.get(pw["template_course_code"]))
        except Fail as err:
            e["error"] = str(err)
    return e


def cmd_export(args):
    save = Save(args.save, args.title_id, args.eboot)
    slot = parse_slot(args.slot)
    fr, pw = save.read_track(slot)
    plain = xcrypt(open(save.track_path(slot), "rb").read(), 0, save.key)  # the game's bytes, unencrypted
    thumbs = {}
    for s in ("M", "L"):
        try:
            thumbs[s] = open(save.thumb_path(slot, s), "rb").read()
        except OSError:
            raise Fail("Track %d has no %s thumbnail (course\\%s\\course%04d.png)." % (slot, s, s, slot))
    try:
        row = save.row_for(slot)
    except Fail:
        row = None
    v = list_values(pw)
    info = {"format": "gt5-course-track", "version": 1, "pwy": "plain",
            "title": pw["title"], "author": pw["author"],
            "template_course_code": pw["template_course_code"],
            "genre": (row or {}).get("genre") or genre_for(save, pw),
            "length": (row or {}).get("length", v["length"]),
            "elevation": (row or {}).get("elevation", v["elevation"]),
            "straight": (row or {}).get("straight", v["straight"]),
            "corner": (row or {}).get("corner", v["corner"]),
            "weather": (row or {}).get("weather", v["weather"]),
            "start_datetime": (row or {}).get("start_datetime", db_time_from_packed(pw["datetime"])),
            "comment": (row or {}).get("comment") or "",
            "from_title_id": save.title_id}
    out = os.path.abspath(args.zip)
    tmp = out + ".writing"
    with zipfile.ZipFile(tmp, "w", zipfile.ZIP_DEFLATED) as z:
        z.writestr("course.json", json.dumps(info, indent=1, ensure_ascii=False))
        z.writestr("course.pwy", plain)
        z.writestr("thumb_M.png", thumbs["M"])
        z.writestr("thumb_L.png", thumbs["L"])
    os.replace(tmp, out)
    print("Exported track %d \"%s\" to %s" % (slot, pw["title"], out))


# The track list groups tracks by the course label of the scenery they were made in
# (t_course_files.genre). A template code is 0x29 (the SpecDB COURSE table) << 32 | the row id;
# labels and ids from the 1.00 SpecDB's COURSE label file, names as Arcade > My Tracks shows them
# (in capitals). The game shows no name for template02-04 (it prints the label). Themes added by
# updates are not in this list: for those the label comes from the zip or another track.
KNOWN_THEMES = {
    "0x00000029000000F1": ("template01", "LI\u00c8GE GRAVEL"),
    "0x00000029000000F2": ("template02", None),
    "0x00000029000000F5": ("template03", None),
    "0x00000029000000F6": ("template04", None),
    "0x0000002900000100": ("template05", "EIFEL CIRCUIT"),
    "0x0000002900000101": ("template06", "TOSCANA TARMAC"),
    "0x0000002900000102": ("template07", "MT ASO TARMAC"),
    "0x0000002900000103": ("template08", "ALASKA SNOW"),
    "0x0000002900000105": ("template10", "EIFEL KART TRACK"),
    "0x0000002900000106": ("template11", "TOKYO BAY KART TRACK"),
}
KNOWN_GENRES = {code: label for code, (label, _) in KNOWN_THEMES.items()}
SCENERY_NAMES = {label: name for label, name in KNOWN_THEMES.values() if name}


def genre_for(save, pw):
    code = pw["template_course_code"]
    try:
        rows = save.db().rows()
    except Fail:
        rows = []
    for r in rows:
        slot = slot_of_name(r.get("filename"))
        if slot is None or not r.get("genre"):
            continue
        try:
            _, other = save.read_track(slot)
        except Fail:
            continue
        if other["template_course_code"] == code:
            return r["genre"]
    return KNOWN_GENRES.get(code)


ZIP_LIMITS = {"course.json": 1 << 20, "course.pwy": 16 << 20, "thumb_M.png": 4 << 20, "thumb_L.png": 4 << 20}


def read_zip(path):
    try:
        z = zipfile.ZipFile(path)
    except (OSError, zipfile.BadZipFile):
        raise Fail("%s is not a track zip." % path)
    with z:
        names = {i.filename: i for i in z.infolist()}
        missing = [n for n in ZIP_LIMITS if n not in names]
        if missing:
            raise Fail("The zip is missing %s, so it is not a track made by export." % ", ".join(missing))
        files = {}
        for n, limit in ZIP_LIMITS.items():
            if names[n].file_size > limit:
                raise Fail("%s in the zip is too large to be a track." % n)
            try:
                files[n] = z.read(n)
            except (zipfile.BadZipFile, OSError, RuntimeError, NotImplementedError):
                raise Fail("%s in the zip is damaged." % n)
    try:
        info = json.loads(files["course.json"].decode("utf-8"))
        if not isinstance(info, dict) or info.get("format") != "gt5-course-track":
            raise ValueError
    except ValueError:
        raise Fail("course.json in the zip is not a track description.")
    for n in ("thumb_M.png", "thumb_L.png"):
        if files[n][:8] != b"\x89PNG\r\n\x1a\n":
            raise Fail("%s in the zip is not a PNG picture." % n)
    return info, files


def cmd_import(args):
    save = Save(args.save, args.title_id, args.eboot)
    info, files = read_zip(args.zip)
    try:
        fr, pw = decode_track(files["course.pwy"], save.key)
        check_pathway(pw)
    except (ValueError, struct.error) as e:
        raise Fail("The track in the zip cannot be used: %s." % e)
    db = save.db()
    rows = db.rows()
    genre = args.genre or info.get("genre") or genre_for(save, pw)
    if not genre or not re.fullmatch(r"[A-Za-z0-9_]{1,64}", str(genre)):
        raise Fail("Cannot tell which scenery this track uses for the track list. Run again with --genre "
                   "and the name another track of the same scenery has in \"list\" (e.g. template06).")
    must_not_run(args)
    used = {slot_of_name(r.get("filename")) for r in rows}
    slot = 1
    while (slot in used or os.path.exists(save.track_path(slot)) or os.path.exists(save.thumb_path(slot, "M"))
           or os.path.exists(save.thumb_path(slot, "L"))):
        slot += 1
    if slot > 9999:
        raise Fail("There is no free track slot left.")
    v = list_values(pw)

    def num(name, default):
        x = info.get(name, default)
        return x if isinstance(x, (int, float)) and math.isfinite(x) else default

    local_users = [r.get("local_userid") for r in rows if isinstance(r.get("local_userid"), int)]
    fname, mname, lname = Save.game_names(slot)
    row = {"filename": fname, "title": pw["title"], "genre": genre, "length": f32r(pw["length"]),
           "favorite": 0 if args.no_favorite else 1, "online": 0,
           "comment": str(info.get("comment") or ""), "datetime": db_time_now(), "grim_course_id": 0,
           "local_userid": max(set(local_users), key=local_users.count) if local_users else 1,
           "thumbnail_filename": mname, "elevation": float(num("elevation", v["elevation"])),
           "straight": float(num("straight", v["straight"])), "corner": int(num("corner", v["corner"])),
           "thumbnail_L_filename": lname, "author": pw["author"], "weather": int(num("weather", v["weather"])),
           "start_datetime": int(num("start_datetime", db_time_from_packed(pw["datetime"])))}

    def add(con):
        nid = (con.execute("SELECT MAX(id) FROM t_course_files").fetchone()[0] or 0) + 1
        cols = ["id"] + list(row)
        con.execute("INSERT INTO t_course_files (%s) VALUES (%s)" % (", ".join(cols), ", ".join("?" * len(cols))),
                    [nid] + list(row.values()))

    try:
        db.change(add)
    except sqlite3.Error as e:
        raise Fail("The game's track list could not take the track (%s); nothing was changed." % e)
    stamp = stamp_now()
    written = []
    try:
        for path, data in ((save.track_path(slot), encode_track(fr, pw, save.key)),
                           (save.thumb_path(slot, "M"), files["thumb_M.png"]),
                           (save.thumb_path(slot, "L"), files["thumb_L.png"])):
            write_file(path, data)
            written.append(path)
        backup = db.save(stamp)
    except OSError as e:
        for p in written:
            try:
                os.remove(p)
            except OSError:
                pass
        raise Fail("Could not write the save (%s); nothing was changed." % e.strerror)
    print("Imported \"%s\" as track %d (course%04d.pwy). The old track list is kept in %s"
          % (pw["title"], slot, slot, os.path.basename(backup)))


def update_row(save, slot, values, stamp):
    """Change the list entry of a slot, if the list has one. Returns the backup name or None."""
    db = save.db()
    if save.row_for(slot, db.rows()) is None:
        return None
    name = Save.game_names(slot)[0]
    sets = ", ".join("%s = ?" % k for k in values)
    db.change(lambda con: con.execute("UPDATE t_course_files SET %s WHERE filename = ?" % sets,
                                      list(values.values()) + [name]))
    return db.save(stamp)


def save_track(save, slot, fr, pw, stamp):
    p = save.track_path(slot)
    data = encode_track(fr, pw, save.key)
    decode_track(data, save.key)  # must read back
    if os.path.isfile(p):
        shutil.copy2(p, "%s.backup-%s" % (p, stamp))
    write_file(p, data)


def cmd_set_title(args):
    save = Save(args.save, args.title_id, args.eboot)
    slot = parse_slot(args.slot)
    title = args.title.strip()
    if not title or len(title.encode("utf-8")) > 64 or any(ord(c) < 32 for c in title):
        raise Fail("A title needs 1 to 64 bytes of text with no line breaks.")
    fr, pw = save.read_track(slot)
    must_not_run(args)
    pw["title"] = title
    stamp = stamp_now()
    save.db()  # opens it before anything is written, so a bad key stops here
    save_track(save, slot, fr, pw, stamp)
    backup = update_row(save, slot, {"title": title}, stamp)
    print("Track %d is now called \"%s\"%s" % (slot, title, "" if backup else " (it is not in the game's list)"))


def cmd_read(args):
    save = Save(args.save, args.title_id, args.eboot)
    slot = parse_slot(args.slot)
    fr, pw = save.read_track(slot)
    doc = {"format": "gt5-pwy", "frame": fr, "pathway": pw}
    with open(args.json, "w", encoding="utf-8") as f:
        json.dump(doc, f, indent=1, ensure_ascii=False)
    print("Wrote track %d \"%s\" to %s" % (slot, pw["title"], args.json))


def cmd_write(args):
    save = Save(args.save, args.title_id, args.eboot)
    slot = parse_slot(args.slot)
    try:
        with open(args.json, encoding="utf-8") as f:
            doc = json.load(f)
    except (OSError, ValueError) as e:
        raise Fail("Cannot read %s as JSON (%s)." % (args.json, e))
    pw = doc.get("pathway", doc) if isinstance(doc, dict) else None
    fr = doc.get("frame") if isinstance(doc, dict) and "pathway" in doc else None
    try:
        data = frame(build_pathway(pw), fr)
        fr2, pw2 = decode_track(data, save.key)
        check_pathway(pw2)
    except (ValueError, KeyError, TypeError, AttributeError, struct.error) as e:
        raise Fail("The JSON is not a complete track (%s: %s)." % (type(e).__name__, e))
    exists = os.path.isfile(save.track_path(slot))
    in_list = save.row_for(slot) is not None
    if not exists and not in_list:
        raise Fail("Slot %d is empty. Make or import a track there first." % slot)
    must_not_run(args)
    stamp = stamp_now()
    save_track(save, slot, fr2, pw2, stamp)
    v = list_values(pw2)
    backup = update_row(save, slot, {"title": pw2["title"], "author": pw2["author"], "length": v["length"],
                                     "elevation": v["elevation"], "straight": v["straight"],
                                     "corner": v["corner"],
                                     "start_datetime": db_time_from_packed(pw2["datetime"])}, stamp)
    print("Wrote \"%s\" into track %d%s" % (pw2["title"], slot, "" if backup else " (it is not in the game's list)"))


def main(argv=None):
    ap = argparse.ArgumentParser(prog="course_tracks.py", description="List, share and edit GT5 Course Maker tracks.")
    ap.add_argument("--save", help="save folder (default: this install's hdd0\\game)")
    ap.add_argument("--title-id", help="game folder to use, e.g. BCES00569")
    ap.add_argument("--eboot", help="take the save key from this decrypted EBOOT.elf")
    ap.add_argument("--force", action="store_true", help="change the save even while gt5.exe runs")
    sub = ap.add_subparsers(dest="cmd", required=True)
    p = sub.add_parser("list")
    p.add_argument("dir", nargs="?")
    p.set_defaults(fn=cmd_list)
    p = sub.add_parser("export")
    p.add_argument("slot")
    p.add_argument("zip")
    p.set_defaults(fn=cmd_export)
    p = sub.add_parser("import")
    p.add_argument("zip")
    p.add_argument("--no-favorite", action="store_true")
    p.add_argument("--genre")
    p.set_defaults(fn=cmd_import)
    p = sub.add_parser("set-title")
    p.add_argument("slot")
    p.add_argument("title")
    p.set_defaults(fn=cmd_set_title)
    p = sub.add_parser("read")
    p.add_argument("slot")
    p.add_argument("json")
    p.set_defaults(fn=cmd_read)
    p = sub.add_parser("write")
    p.add_argument("slot")
    p.add_argument("json")
    p.set_defaults(fn=cmd_write)
    # options are accepted before or after the command
    pre = argparse.ArgumentParser(add_help=False)
    for a in ("--save", "--title-id", "--eboot"):
        pre.add_argument(a)
    pre.add_argument("--force", action="store_true")
    known, rest = pre.parse_known_args(argv)
    args = ap.parse_args(rest)
    for k in ("save", "title_id", "eboot"):
        if getattr(known, k):
            setattr(args, k, getattr(known, k))
    args.force = args.force or known.force
    if not hasattr(args, "dir"):
        args.dir = None
    try:
        args.fn(args)
    except Fail as e:
        sys.stderr.write("course_tracks: %s\n" % e)
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main())
