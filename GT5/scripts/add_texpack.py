#!/usr/bin/env python3
"""A texture pack into GT5/textures/replace, on Linux (setup.sh --textures calls it; on Windows: add_texpack.ps1).

    bash setup.sh --textures <zip or folder>   puts it in
    bash setup.sh --textures off               keeps every pack in GT5/textures/off, out of use (on: back again)
    bash setup.sh --textures list              what is there

What it takes: a pack as it is shared (a zip, or its unpacked folder), or the textures folder of another install of the
port, with all the packs that are in use there. Only the pictures (.dds, .png) and the packs' own notes (.txt) go in. A
zip is a stranger's file: names that lead out of the folder and links are refused, and the space is looked at first.
Everything is unpacked in a folder the game doesn't read and moved into place at the end, so a copy that is cut short leaves
nothing in use.
"""
import argparse
import os
import re
import shutil
import stat
import sys
import zipfile
import zlib

HERE = os.path.dirname(os.path.abspath(__file__))
PICTURE = re.compile(r"^[0-9A-Fa-f]{16}([_.\- ].*)?\.(dds|png)$", re.I | re.S)      # as rsx_texpack.c reads a name: the texture's number first
KEEP = (".dds", ".png", ".txt")
OLD_TOOL = re.compile(r"^settings (?:scale [1-9][0-9]* .*|liveries) tool GT5TexPack [123]\s*$", re.M)      # (ModPacks.cs, HdRepair)
SPARE = 500 << 20


class Stop(Exception):
    pass


def say(s=""):
    print(s, flush=True)


def gb(n):
    return "%.1f GB" % (n / 2**30) if n >= 2**29 else "%d MB" % max(1, n >> 20)


def child(folder, name):
    """The folder's entry of this name whatever its capitals ("" = none)."""
    try:
        there = sorted(os.listdir(folder))
    except OSError:
        return ""
    if name in there:
        return os.path.join(folder, name)
    return next((os.path.join(folder, n) for n in there if n.lower() == name), "")


def parts_of(name):
    """A zip entry's name as its parts, or None when this won't write it."""
    p = name.replace("\\", "/").split("/")
    if any(x in ("", ".", "..") or ":" in x or any(ord(c) < 32 or ord(c) == 127 for c in x) or len(os.fsencode(x)) > 240 for x in p):
        return None
    return p


def read_zip(z):
    """[(parts, size, entry)] of the files this takes."""
    out = []
    for i in z.infolist():
        if i.is_dir() or i.filename.endswith("\\"):
            continue
        kind = stat.S_IFMT(i.external_attr >> 16)
        p = parts_of(i.filename)
        if p is None or kind not in (0, stat.S_IFREG):
            raise Stop("That zip has a file name this won't write (%s). Nothing was changed." % ascii(i.filename)[1:-1][:120])
        if p[-1].lower().endswith(KEEP) and p[0] != "__MACOSX":
            if i.flag_bits & 1:
                raise Stop("That zip has a password. Unpack it first, then give its folder.")
            out.append((p, i.file_size, i))
    return out


def read_folder(top):
    out = []
    for d, dirs, names in os.walk(top):
        dirs[:] = sorted(x for x in dirs if not x.startswith("."))
        rel = [] if d == top else os.path.relpath(d, top).split(os.sep)
        for n in sorted(names):
            p = os.path.join(d, n)
            if n.lower().endswith(KEEP) and stat.S_ISREG(os.lstat(p).st_mode):          # (links stay out)
                out.append((rel + [n], os.path.getsize(p), p))
    return out


def packs_in(files, name, top_name):
    """{pack: [(parts in it, size, from)]}: a textures folder gives the packs in its replace folder, anything else is one pack."""
    low = [[x.lower() for x in p[:-1]] for p, _s, _f in files]
    at = None
    if top_name.lower() == "replace":
        at = []
    elif top_name.lower() == "textures" and any(x[:1] == ["replace"] for x in low):
        at = ["replace"]
    else:
        ways = sorted({tuple(x[:i + 2]) for x in low for i in range(len(x) - 1) if x[i:i + 2] == ["textures", "replace"]}, key=len)
        if ways:
            at = list(ways[0])
        elif any(x[:1] == ["replace"] for x in low) and all(x and x[0] in ("replace", "off", "dump", "made") for x in low if x):
            at = ["replace"]                            # a zip of what is inside a textures folder
    packs = {}
    if at is not None:
        for (p, s, f), x in zip(files, low):
            if x[:len(at)] == at:
                p = p[len(at):]
                packs.setdefault(p[0] if len(p) > 1 else name, []).append((p[1:] if len(p) > 1 else p, s, f))
    else:
        one = {p[0] for p, _s, _f in files}
        cut = 1 if len(one) == 1 and all(len(p) > 1 for p, _s, _f in files) else 0      # one folder at the top: that is the pack
        packs[name] = [(p[cut:], s, f) for p, s, f in files]
    return {k: v for k, v in packs.items() if any(PICTURE.match(p[-1]) for p, _s, _f in v)}


def clean(name):
    return re.sub(r"[^\w\-. ()]+", "_", name).strip(" .")[:80] or "pack"


def add(tex, path):
    if not os.path.exists(path):
        raise Stop("Not found: " + path)
    replace = child(tex, "replace") or os.path.join(tex, "replace")
    off = child(tex, "off") or os.path.join(tex, "off")
    real, here = os.path.realpath(path), os.path.realpath(tex)
    if real == here or real.startswith(here + os.sep):
        raise Stop("That folder is this game's own textures folder: what is in GT5/textures/replace is used already.")
    zipped = None
    base = os.path.basename(os.path.normpath(path))
    if os.path.isdir(path):
        name, files = clean(base), read_folder(path)
        packs = packs_in(files, name, base)
    else:
        name = clean(os.path.splitext(base)[0])
        if not zipfile.is_zipfile(path):
            raise Stop("That isn't a zip. Unpack it first (in the file manager: right-click, Extract), then give its folder.")
        zipped = zipfile.ZipFile(path)
        files = read_zip(zipped)
        packs = packs_in(files, name, "")
    try:
        if not packs:
            raise Stop("There are no textures in it that this game knows: their file names start with the texture's number, 16 digits and letters.")
        for k in packs:
            if os.path.lexists(os.path.join(replace, k)) or os.path.lexists(os.path.join(off, k)):
                raise Stop("A pack named %s is there already. To put it in again, delete GT5/textures/%s/%s first. Nothing was changed."
                           % (k, "replace" if os.path.lexists(os.path.join(replace, k)) else "off", k))
        need = sum(s for v in packs.values() for _p, s, _f in v)
        os.makedirs(replace, exist_ok=True)             # (it may be a link to a folder on the SD card: all of it happens in there)
        free = shutil.disk_usage(replace).free
        if free < need + SPARE:
            raise Stop("Not enough free space: it needs %s, %s is free. Nothing was changed." % (gb(need + SPARE), gb(free)))
        tmp = os.path.join(replace, ".adding")          # (a name with a dot: the game doesn't look into it)
        shutil.rmtree(tmp, ignore_errors=True)
        count = sum(len(v) for v in packs.values())
        say("Copying %d files, %s..." % (count, gb(need)))
        moved = []
        try:
            n = done = step = 0
            for k, v in packs.items():
                for p, size, f in v:
                    dst = os.path.join(tmp, k, *p)
                    os.makedirs(os.path.dirname(dst), exist_ok=True)
                    with (zipped.open(f) if zipped else open(f, "rb")) as s, open(dst, "xb") as o:
                        shutil.copyfileobj(s, o, 1 << 20)
                    n, done = n + 1, done + size
                    if need and done * 10 // need > step and n < count:
                        step = done * 10 // need
                        say("  %d %%" % (step * 10))
            for k in packs:
                os.replace(os.path.join(tmp, k), os.path.join(replace, k))
                moved.append(k)
        except BaseException as e:
            for k in moved:
                shutil.rmtree(os.path.join(replace, k), ignore_errors=True)
            shutil.rmtree(tmp, ignore_errors=True)
            if isinstance(e, NotImplementedError):
                raise Stop("That zip is packed in a way this can't read. Unpack it first (in the file manager: right-click, Extract), then give its folder.")
            if isinstance(e, (OSError, zipfile.BadZipFile, zlib.error, EOFError, RuntimeError, ValueError)):
                raise Stop("It couldn't be copied (%s). Nothing was changed." % e)
            raise
        shutil.rmtree(tmp, ignore_errors=True)
    finally:
        if zipped:
            zipped.close()
    for k, v in packs.items():
        pics = sum(1 for p, _s, _f in v if PICTURE.match(p[-1]))
        say("Added %s: %d textures." % (k, pics))
        if made_before(os.path.join(replace, k)):
            say("  It was made by an older version of the Windows launcher, which made some cars and rails wrong. Start the launcher on")
            say("  Windows once so that it can put the pack right, then copy it again.")
    say("The game uses them from its next start. Off: bash setup.sh --textures off")


def made_before(pack):
    try:
        with open(os.path.join(pack, "pack.txt"), encoding="utf-8-sig", errors="replace") as f:
            return bool(OLD_TOOL.search(f.read(4096)))
    except OSError:
        return False


def entries(folder):
    try:
        return sorted(n for n in os.listdir(folder) if not n.startswith("."))
    except OSError:
        return []


def switch(tex, on):
    """Every pack from replace to off, or back. A move inside one folder: nothing is copied."""
    replace, off = (child(tex, n) or os.path.join(tex, n) for n in ("replace", "off"))
    src, dst = (off, replace) if on else (replace, off)
    names, stay = entries(src), []
    if not names:
        return say("There is no texture pack to turn %s." % ("on" if on else "off"))
    os.makedirs(dst, exist_ok=True)
    for n in names:
        if os.path.lexists(os.path.join(dst, n)):
            stay.append(n)
        else:
            os.rename(os.path.join(src, n), os.path.join(dst, n))
    if len(stay) < len(names):
        say("Turned %s: %s" % ("on" if on else "off", ", ".join(n for n in names if n not in stay)))
    if stay:
        raise Stop("Left where they are, because GT5/textures/%s has the same names: %s" % (os.path.basename(dst), ", ".join(stay)))


def show(tex):
    for what, n in (("on ", "replace"), ("off", "off")):
        folder = child(tex, n)
        for k in entries(folder) if folder else []:
            p = os.path.join(folder, k)
            pics = [os.path.join(d, x) for d, _, names in os.walk(p) for x in names if PICTURE.match(x)] if os.path.isdir(p) else [p] if PICTURE.match(k) else []
            if pics:
                say("%s  %s: %d textures, %s" % (what, k, len(pics), gb(sum(os.path.getsize(x) for x in pics))))


def main():
    ap = argparse.ArgumentParser(description="Texture packs for the Linux build.")
    ap.add_argument("what", help="a zip or a folder, or: on, off, list")
    ap.add_argument("--gt5", default=os.path.dirname(HERE), help="the GT5 folder (default: this install's)")
    a = ap.parse_args()
    tex = child(os.path.abspath(a.gt5), "textures") or os.path.join(os.path.abspath(a.gt5), "textures")
    try:
        if a.what in ("on", "off"):
            switch(tex, a.what == "on")
        elif a.what == "list":
            show(tex)
        else:
            add(tex, os.path.abspath(os.path.expanduser(a.what)))
    except Stop as e:
        say(str(e))
        return 2
    except (OSError, zipfile.BadZipFile, ValueError) as e:
        say("That didn't work: %s" % e)
        return 2
    except KeyboardInterrupt:
        say("Stopped. Nothing was changed.")
        return 2
    return 0


if __name__ == "__main__":
    sys.exit(main())
