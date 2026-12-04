#!/usr/bin/env python3
"""The mods in GT5/mods: what each one does on this copy of the game, and mods as zip files to share.

    python scripts/mod_tool.py status                       every mod: what it changes, whether it fits this game
    python scripts/mod_tool.py check   <mod.zip | folder>   would this mod install, and what would it do here
    python scripts/mod_tool.py install <mod.zip | folder>   check it, then put it in GT5/mods/<name>
    python scripts/mod_tool.py export  <name> <out.zip>     a mod of yours as a zip someone else can install

--json prints one JSON object instead of text (the launcher's Mods page reads that), --replace lets install put a
newer copy over a mod that is already there, --as <name> gives an exported mod another name.

A mod zip holds one mod.json, at the top or in one folder, and may have text files (.txt, .md) and a picture
(preview.png / .jpg) beside it. Nothing else is ever copied out of a zip: a mod is data this port reads, never a
program. Before a mod goes in, its game-code part is checked against this copy's EBOOT the way scripts/mods.py
checks it at a re-lift, so a mod with a mistake is refused here instead of stopping the next build.

"status" says per mod:
  fits     yes / no (made for another release or update of the game: it does nothing here) / unknown (no EBOOT)
  built    for a mod that changes the game's code: whether the game was built with it (analysis/insn_patches.json,
           which the last re-lift wrote); "no" means it does nothing until the game is built again
  clashes  other mods that change the same place
  mistake  why the game can't be built while this mod is here
"""
import argparse
import hashlib
import io
import json
import os
import re
import shutil
import struct
import sys
import zipfile
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
NAME = re.compile(r"[a-z0-9][a-z0-9-]{0,47}")
# half-rate and unlock-fps come with the port; car-stats is the one the launcher's Car stats window writes.
RESERVED = {"half-rate", "unlock-fps", "car-stats", "event-changes"}
TEXT_EXT, PICTURES = {".txt", ".md"}, {"preview.png", "preview.jpg", "preview.jpeg"}
MAX_JSON, MAX_TEXT, MAX_PICTURE, MAX_EXTRA = 8 << 20, 1 << 20, 4 << 20, 12
LO, HI = 0x00010000, 0x10000000     # where the EBOOT and its data are (src/gt5_moddata.cpp)


class Refused(Exception):
    """Why a mod can't go in: a short code the launcher has words for, and a plain sentence."""
    def __init__(self, why, text):
        Exception.__init__(self, text)
        self.why, self.text = why, text


class Eboot:
    """The decrypted EBOOT.elf: its SHA-1 (what mod.json lists are keyed by) and its loaded bytes by address."""
    def __init__(self, path):
        self.d = Path(path).read_bytes()
        self.sha1 = hashlib.sha1(self.d).hexdigest().upper()
        d = self.d
        e_phoff = struct.unpack(">Q", d[32:40])[0]
        e_phentsize, e_phnum = struct.unpack(">HH", d[54:58])
        self.segs = []
        for i in range(e_phnum):
            o = e_phoff + i * e_phentsize
            p_type, _, p_offset, p_vaddr, _, p_filesz, p_memsz = struct.unpack(">IIQQQQQ", d[o:o + 48])
            if p_type == 1 and p_memsz:
                self.segs.append((p_vaddr, p_offset, p_filesz, p_memsz))

    def word(self, addr):
        """The instruction word at addr, as scripts/mods.py reads it (file bytes only)."""
        for va, off, fsz, _ in self.segs:
            if fsz and va <= addr < va + fsz - 3:
                return struct.unpack(">I", self.d[off + addr - va:off + addr - va + 4])[0]
        return None

    def find(self, words):
        pat = b"".join(struct.pack(">I", w) for w in words)
        out = []
        for va, off, fsz, _ in self.segs:
            i = self.d.find(pat, off, off + fsz)
            while i >= 0:
                if (i - off) % 4 == 0:
                    out.append(va + i - off)
                i = self.d.find(pat, i + 1, off + fsz)
        return out

    def data(self, addr, n):
        """n bytes as the game finds them once the EBOOT is loaded (zeros past a segment's file part), or None."""
        for va, off, fsz, msz in self.segs:
            if va <= addr and addr + n <= va + msz:
                o = addr - va
                got = self.d[off + o:off + min(o + n, fsz)] if o < fsz else b""
                return got + b"\0" * (n - len(got))
        return None


def load_eboot(gt5):
    f = Path(gt5) / "input" / "EBOOT.elf"
    try:
        return Eboot(f) if f.is_file() else None
    except (OSError, struct.error):
        return None


def nonempty_lists(part):
    return isinstance(part, dict) and any(isinstance(v, list) and v for v in part.values())


def check_code(name, m, eb):
    """The "patches" part against this EBOOT, as scripts/mods.py does it.
    -> (state, detail, [(addr, orig, new)]): none | unknown | other | ok | error."""
    part = m.get("patches")
    if not nonempty_lists(part):
        return "none", "", []
    for key, lst in part.items():
        if not isinstance(lst, list) or any(not isinstance(p, dict) for p in lst):
            return "error", "\"patches\" holds lists of {addr, orig, new} or {find, new}", []
    if not NAME.fullmatch(name):
        return "error", "its name must be lowercase letters, digits and dashes", []
    if eb is None:
        return "unknown", "", []
    mine = part.get(eb.sha1) or part.get(eb.sha1.lower()) or part.get("*")
    if not mine:
        return "other", "it has no list for this copy of the game", []
    out = []
    for p in mine:
        if "find" in p:
            try:
                words = [int(w, 16) for w in str(p["find"]).split()]
                at = int(p.get("at", 0))
                if not words or not 0 <= at < len(words):
                    raise ValueError
            except (ValueError, TypeError):
                return "error", "\"find\" is a run of hex instruction words, \"at\" an index into it", []
            hits = eb.find(words)
            if len(hits) != 1:
                return "other", f"its code turns up {len(hits)} times in this copy of the game, not once", []
            addr, orig = hits[0] + 4 * at, words[at]
            try:
                new = int(str(p["new"]), 0)
            except (KeyError, ValueError):
                return "error", "each patch needs \"new\" as a number", []
        else:
            try:
                addr, orig, new = (int(str(p[k]), 0) for k in ("addr", "orig", "new"))
            except (KeyError, ValueError):
                return "error", "each patch needs addr, orig and new as numbers", []
            have = eb.word(addr)
            if have is None:
                return "error", f"0x{addr:08X} is not in the game's code", []
            if have != orig:
                return "error", f"0x{addr:08X} holds 0x{have:08X}, the mod expects 0x{orig:08X}", []
        out.append((addr, orig, new & 0xFFFFFFFF))
    return "ok", "", out


def read_writes(lst):
    """One "data" list -> [(addr, orig bytes, new bytes)], or None when it can't be read (gt5_moddata.cpp's rules)."""
    if not isinstance(lst, list):
        return None
    out = []
    for w in lst:
        if not isinstance(w, dict):
            return None
        a, o, n = w.get("addr"), w.get("orig"), w.get("new")
        if not isinstance(o, str) or not isinstance(n, str):
            return None
        try:
            addr = int(a, 0) if isinstance(a, str) else int(a) if isinstance(a, (int, float)) and a >= 0 else None
            ob, nb = bytes.fromhex(re.sub(r"\s+", "", o)), bytes.fromhex(re.sub(r"\s+", "", n))
        except (ValueError, TypeError):
            return None
        if addr is None or not ob or len(ob) != len(nb) or addr < LO or addr + len(nb) > HI:
            return None
        out.append((addr, ob, nb))
    return out


def check_data(m, eb):
    """The "data" part. -> (state, detail, [(addr, length)]): none | unknown | other | ok | error."""
    part = m.get("data")
    if not nonempty_lists(part):
        return "none", "", []
    lists = []
    for key, lst in part.items():
        if isinstance(lst, list) and not lst:
            continue
        w = read_writes(lst)
        if w is None:
            return "error", "a \"data\" list holds {addr, orig, new} with orig and new as hex bytes of one length", []
        lists.append(w)
    if eb is None:
        return "unknown", "", []
    for w in lists:                     # the first list whose every "orig" is there is the one the game writes
        if all(eb.data(a, len(o)) == o for a, o, _ in w):
            return "ok", "", [(a, len(o)) for a, o, _ in w]
    return "other", "none of its lists matches this copy of the game", []


def check_cars(m):
    if "cars" not in m:
        return "none", ""
    cars = m["cars"]
    if not isinstance(cars, dict) or any(not isinstance(v, dict) for v in cars.values()):
        return "error", "\"cars\" holds a car label with its values, such as {\"_500_f_68\": {\"weight\": 450}}"
    return "ok", ""


def check_events(m):
    if "events" not in m:
        return "none", ""
    ev = m["events"]
    if not isinstance(ev, dict) or any(not isinstance(v, dict) for v in ev.values()):
        return "error", "\"events\" holds an event file (or \"*\") with its values, such as {\"*\": {\"prize\": \"x2\"}}"
    return "ok", ""


def built_in(gt5, name, patches):
    """Was the game's code last lifted with these patches of this mod (analysis/insn_patches.json)? A copy of the
    game that was built somewhere else has no such list: then, does its gt5.exe know the mod's switch at all."""
    guard = "g_mod_" + name.replace("-", "_")
    listed = Path(gt5) / "analysis" / "insn_patches.json"
    if not listed.is_file():
        try:
            import mmap
            with open(Path(gt5) / "build" / "gt5.exe", "rb") as f, mmap.mmap(f.fileno(), 0, access=mmap.ACCESS_READ) as mm:
                return mm.find(("GT5_MOD_" + name.replace("-", "_").upper()).encode() + b"\0") >= 0
        except (OSError, ValueError):
            return False
    try:
        have = json.loads(listed.read_text(encoding="utf-8"))["patches"]
    except (OSError, ValueError, KeyError):
        return False
    mine = {(int(p["addr"], 0), int(p["new"], 0)) for p in have if p.get("guard") == guard}
    return mine == {(a, n) for a, _, n in patches}


def has_files(folder):
    """Does the mod's folder hold a files folder with a file in it (src/gt5_modfiles.cpp: they replace the game's)?"""
    try:
        return any(p.is_file() for p in (Path(folder) / "files").rglob("*"))
    except OSError:
        return False


def describe(name, m, eb, gt5, files=False):
    """What one mod.json does on this copy of the game (files: its folder has a files folder)."""
    s = lambda k: str(m.get(k) or "") if isinstance(m.get(k), (str, int, float)) else ""
    cs, cd, cp = check_code(name, m, eb)
    ds, dd, dr = check_data(m, eb)
    ks, kd = check_cars(m)
    es, ed = check_events(m)
    r = {"name": name, "title": s("title"), "author": s("author"), "version": s("version"), "url": s("url"),
         "description": s("description"), "source": s("source"), "default": m.get("default") is True,
         "switch": "GT5_MOD_" + name.replace("-", "_").upper(),
         "code": cs != "none", "data": ds != "none", "cars": ks != "none", "events": es != "none", "files": bool(files),
         "mistake": "", "why": "", "built": None, "clashes": [], "_code": cp, "_data": dr}
    for state, detail in ((cs, cd), (ds, dd), (ks, kd), (es, ed)):
        if state == "error":
            r["mistake"] = detail
            break
    if not (r["code"] or r["data"] or r["cars"] or r["events"] or r["files"]):
        r["fits"], r["why"] = False, "it changes nothing: it has no \"patches\", \"data\", \"cars\" or \"events\" part and no files folder"
    elif r["mistake"]:
        r["fits"] = False
    elif "ok" in (cs, ds, ks, es) or r["files"]:
        r["fits"] = True
    elif "unknown" in (cs, ds):
        r["fits"] = None
    else:
        r["fits"], r["why"] = False, cd or dd
    if cs == "ok":
        r["built"] = built_in(gt5, name, cp)
    return r


def find_clashes(mods):
    """Mods that change the same instruction or the same bytes: each gets the others' names."""
    for i, a in enumerate(mods):
        for b in mods[i + 1:]:
            code = {x[0] for x in a["_code"]} & {x[0] for x in b["_code"]}
            data = any(x < y + m and y < x + n for x, n in a["_data"] for y, m in b["_data"])
            if code or data:
                a["clashes"].append(b["name"])
                b["clashes"].append(a["name"])


def public(r):
    return {k: v for k, v in r.items() if not k.startswith("_")}


def status(gt5):
    eb = load_eboot(gt5)
    mods = []
    d = Path(gt5) / "mods"
    for mj in sorted(d.glob("*/mod.json")) if d.is_dir() else []:
        folder = mj.parent.name
        try:
            m = json.loads(mj.read_text(encoding="utf-8-sig"))
            if not isinstance(m, dict):
                raise ValueError("not an object")
        except (OSError, ValueError) as e:
            mods.append({"name": folder, "folder": folder, "title": "", "author": "", "version": "", "url": "",
                         "description": "", "source": "", "default": False, "switch": "", "code": False, "data": False,
                         "cars": False, "events": False, "files": False, "fits": False, "why": "", "built": None, "clashes": [], "_code": [], "_data": [],
                         "mistake": f"mod.json can't be read ({e})"})
            continue
        r = describe(str(m.get("name") or folder), m, eb, gt5, has_files(mj.parent))
        r["folder"] = folder
        mods.append(r)
    find_clashes([m for m in mods if m["fits"]])
    return {"eboot": eb.sha1 if eb else "", "mods": [public(m) for m in mods]}


# ---- a mod as a zip or a folder -------------------------------------------------------------------------------------

def extra_ok(name, size):
    """A file beside mod.json that goes along: a text file or the preview picture, of a sane size."""
    low = name.lower()
    if low in PICTURES:
        return size <= MAX_PICTURE
    return os.path.splitext(low)[1] in TEXT_EXT and size <= MAX_TEXT


def read_package(src):
    """-> (mod.json's bytes, {file name: bytes} of what goes along, [names left out])."""
    src = Path(src)
    if src.is_dir():
        mj = src / "mod.json"
        inner = [p for p in src.glob("*/mod.json")]
        if not mj.is_file() and len(inner) == 1:
            mj = inner[0]
        if not mj.is_file():
            raise Refused("nomod", "There's no mod.json in that folder")
        if mj.stat().st_size > MAX_JSON:
            raise Refused("toobig", "Its mod.json is too big")
        extras, left = {}, []
        for p in sorted(mj.parent.iterdir()):
            if p.name == "mod.json":
                continue
            if p.is_file() and extra_ok(p.name, p.stat().st_size) and len(extras) < MAX_EXTRA:
                extras[p.name] = p.read_bytes()
            else:
                left.append(p.name)
        return mj.read_bytes(), extras, left
    if not src.is_file():
        raise Refused("nofile", f"There's no file {src}")
    try:
        z = zipfile.ZipFile(src)
    except (zipfile.BadZipFile, OSError):
        raise Refused("nozip", "This isn't a zip that can be read")
    with z:
        infos = [i for i in z.infolist() if not i.is_dir()]
        if len(infos) > 2000:
            raise Refused("notmod", "This zip isn't a mod for GT5\\mods (it has too many files)")
        names = [i.filename.replace("\\", "/") for i in infos]
        mods = [n for n in names if n.split("/")[-1] == "mod.json" and n.count("/") <= 1]
        if not mods:
            raise Refused("nomod", "This zip has no mod.json: it isn't a mod for GT5\\mods")
        if len(mods) > 1:
            raise Refused("many", "This zip holds more than one mod: install them one at a time")
        base = mods[0][:-len("mod.json")]
        info = infos[names.index(mods[0])]
        if info.file_size > MAX_JSON:
            raise Refused("toobig", "Its mod.json is too big")
        try:
            raw = z.read(info)
            extras, left = {}, []
            for i, n in zip(infos, names):
                if n == mods[0]:
                    continue
                leaf = n[len(base):] if n.startswith(base) else None
                if leaf and "/" not in leaf and extra_ok(leaf, i.file_size) and len(extras) < MAX_EXTRA:
                    extras[leaf] = z.read(i)
                else:
                    left.append(n)
        except (zipfile.BadZipFile, OSError, RuntimeError):
            raise Refused("nozip", "This zip can't be read (damaged, or it has a password)")
        return raw, extras, left


def check_package(src, gt5, rename=None):
    """Read and check a mod. -> (name, what it does here, mod.json bytes, extras, left out)."""
    raw, extras, left = read_package(src)
    try:
        m = json.loads(raw.decode("utf-8-sig"))
        if not isinstance(m, dict):
            raise ValueError
    except (ValueError, UnicodeDecodeError):
        raise Refused("badjson", "Its mod.json isn't valid JSON")
    if rename:
        m["name"] = rename
        raw = (json.dumps(m, indent=2, ensure_ascii=False) + "\n").encode("utf-8")
    name = m.get("name")
    if not isinstance(name, str) or not NAME.fullmatch(name):
        raise Refused("badname", "Its mod.json needs a \"name\" of lowercase letters, digits and dashes (48 at most)")
    if name in RESERVED:
        raise Refused("reserved", f"The name {name} is one the port uses itself: the mod needs another \"name\"")
    # A files folder (changed copies of the game's files) is not carried in a zip or installed from here.
    if any(x == "files" or "/files/" in "/" + x.replace("\\", "/") for x in left):
        raise Refused("files", "This mod comes with a files folder, which a zip doesn't carry: "
                               "copy the mod's folder into GT5\\mods by hand")
    r = describe(name, m, load_eboot(gt5), gt5)
    if not (r["code"] or r["data"] or r["cars"] or r["events"]):
        raise Refused("empty", "This mod changes nothing: its mod.json has no \"patches\", \"data\", \"cars\" or \"events\" part")
    if r["mistake"]:
        raise Refused("mistake", r["mistake"])
    return name, r, raw, extras, left


def install(src, gt5, replace=False):
    name, r, raw, extras, left = check_package(src, gt5)
    dest = Path(gt5) / "mods" / name
    try:
        s, d = Path(src).resolve(), dest.resolve()
        same = Path(src).is_dir() and dest.exists() and (s == d or s in d.parents or d in s.parents)
    except OSError:
        same = False
    if same:
        raise Refused("there", f"That folder is the installed mod {name} itself")
    was_there = dest.exists()
    if was_there and not replace:
        raise Refused("there", f"A mod named {name} is already there")
    tmp = dest.parent / (".adding-" + name)
    if tmp.exists():
        shutil.rmtree(tmp)
    tmp.mkdir(parents=True)
    (tmp / "mod.json").write_bytes(raw)
    for n, b in extras.items():
        (tmp / n).write_bytes(b)
    if was_there:
        shutil.rmtree(dest)
    tmp.rename(dest)
    r = public(r)
    r.update(left_out=left, replaced=was_there)
    return r


def export(folder, out, gt5, rename=None):
    if not NAME.fullmatch(folder):
        raise Refused("nomod", f"There's no mod {folder} in GT5\\mods")
    src = Path(gt5) / "mods" / folder
    if not (src / "mod.json").is_file():
        raise Refused("nomod", f"There's no mod {folder} in GT5\\mods")
    try:
        m = json.loads((src / "mod.json").read_text(encoding="utf-8-sig"))
    except (OSError, ValueError):
        m = None
    if not isinstance(m, dict):
        raise Refused("badjson", "Its mod.json isn't valid JSON")
    if m.get("source") == "rpcs3":
        raise Refused("rpcs3", "This mod was made from RPCS3's patch list, which is its authors' work: "
                               "anyone can add the same patch from the launcher's Mods page")
    if rename is None and str(m.get("name") or folder) in RESERVED:
        raise Refused("reserved", "Give it a name of its own (--as <name>): this one is the port's")
    name, r, raw, extras, _ = check_package(src, gt5, rename)
    out = Path(out)
    buf = io.BytesIO()
    with zipfile.ZipFile(buf, "w", zipfile.ZIP_DEFLATED) as z:
        z.writestr(f"{name}/mod.json", raw)
        for n, b in extras.items():
            z.writestr(f"{name}/{n}", b)
    out.parent.mkdir(parents=True, exist_ok=True)
    out.write_bytes(buf.getvalue())
    r = public(r)
    r["zip"] = str(out)
    return r


def words(r):
    kinds = [k for k, on in (("the game's code", r["code"]), ("the game's data", r["data"]), ("car stats", r["cars"]),
                             ("the game's events", r.get("events")), ("files of the game", r.get("files"))) if on]
    line = f"{r['name']}: changes " + (" and ".join(kinds) if kinds else "nothing")
    if r["mistake"]:
        line += f"\n    MISTAKE: {r['mistake']} (the game can't be built while this mod is here)"
    elif r["fits"] is False:
        line += f"\n    does nothing on this copy of the game: {r['why'] or 'made for another release or update'}"
    elif r["fits"] is None:
        line += "\n    can't tell whether it fits: there's no GT5\\input\\EBOOT.elf here"
    if r["built"] is False:
        line += "\n    not in the game yet: build the game again (launcher: Mods, Build the game again)"
    if r["clashes"]:
        line += "\n    changes the same place as " + ", ".join(r["clashes"])
    return line


def main():
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    ap.add_argument("what", choices=["status", "check", "install", "export"])
    ap.add_argument("args", nargs="*")
    ap.add_argument("--gt5", default=str(ROOT), help="the GT5 folder (default: this script's)")
    ap.add_argument("--json", action="store_true")
    ap.add_argument("--replace", action="store_true")
    ap.add_argument("--as", dest="rename", default=None)
    a = ap.parse_args()
    for s in (sys.stdout, sys.stderr):
        try:
            s.reconfigure(encoding="utf-8")
        except (AttributeError, ValueError):
            pass
    need = {"status": 0, "check": 1, "install": 1, "export": 2}[a.what]
    if len(a.args) != need:
        ap.error(f"{a.what} takes {need} argument(s)")
    if a.rename is not None and not NAME.fullmatch(a.rename):
        ap.error("--as takes lowercase letters, digits and dashes")
    try:
        if a.what == "status":
            r = status(a.gt5)
            if a.json:
                print(json.dumps(r))
            else:
                print(f"This copy of the game: {r['eboot'] or 'no GT5/input/EBOOT.elf'}")
                for m in r["mods"]:
                    print(words(m))
                if not r["mods"]:
                    print("No mods in GT5\\mods.")
            return 0
        if a.what == "check":
            name, r, _, _, left = check_package(a.args[0], a.gt5)
            r = public(r)
            r["left_out"] = left
        elif a.what == "install":
            r = install(a.args[0], a.gt5, a.replace)
        else:
            r = export(a.args[0], a.args[1], a.gt5, a.rename)
    except Refused as e:
        plain = "This mod has a mistake: " + e.text if e.why == "mistake" else e.text
        print(json.dumps({"ok": False, "why": e.why, "text": e.text}) if a.json else plain)
        return 1
    except OSError as e:
        print(json.dumps({"ok": False, "why": "io", "text": str(e)}) if a.json else str(e))
        return 1
    r["ok"] = True
    if a.json:
        print(json.dumps(r))
    else:
        print({"check": "This mod can be installed.", "install": "Installed.", "export": f"Written: {r.get('zip', '')}"}[a.what])
        print(words(r))
        if r.get("left_out"):
            print("    left out of it (a mod is a mod.json, text files and a preview picture): " + ", ".join(r["left_out"][:8]))
    return 0


if __name__ == "__main__":
    sys.exit(main())
