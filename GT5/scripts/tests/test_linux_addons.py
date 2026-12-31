"""Tests for game_version.py's add-ons: the GT5 Sound mod and the Master Mod's Debug Cam (setup.sh --sound-mod, --debug-cam).

A made-up game with a tiny made-up mod, two add-ons and a Sound mod zip, all in a folder of its own that is deleted at the
end. In this game K/4D names a table and the table names every file with its checksum, so "the game would find all it asks
for" can be checked after every step. Nothing real is read or written, and nothing goes out to the internet.

  on, off, on again; one after the other; with the lists as Windows writes them
  a zip for another game, another Master Mod, one part alone, no zip at all, a damaged one, one that lies about its size
  names that lead out of the folder, links
  no space, and a disk that is full at every write
  stopped at every step: the game is whole (or the add-on is marked as half on, where it replaces more than K/4D), the
  same command finishes the job, "off" and what play.sh does before a start give the mod back

  python test_linux_addons.py [--work DIR]
Prints "ok    <name>" or "FAIL  <name>  (why)"; the last line is "<n> failed"; the exit code is the number of failures.
"""
import argparse, contextlib, errno, hashlib, io, json, os, shutil, struct, sys, tempfile, zipfile

HERE = os.path.dirname(os.path.abspath(__file__))
sys.dont_write_bytecode = True
sys.path.insert(0, os.path.dirname(HERE))
import game_version as gv

ID, OTHER = "BCES00569", "BCUS98114"
MOD, MOD2 = "GT5_2.11_Master_Mod_9.0.0_(EU-%s)" % ID, "GT5_2.11_Master_Mod_9.0.1_(EU-%s)" % ID
SOUND, CAM = gv.SOUND_MOD, gv.DEBUG_CAM
fails = 0


def expect(name, why):
    """why: "" or None = it is as it should be."""
    global fails
    print("ok    " + name if not why else "FAIL  %s  (%s)" % (name, why), flush=True)
    fails += bool(why)


# ---- The made-up game ----------------------------------------------------------------------------------------------
def world(table, base, files):
    own = {r: ("%s of %s\n" % (r, table)).encode() * 40 for r in files}
    named = dict(base["named"], **{r: hashlib.sha1(b).hexdigest() for r, b in own.items()})
    own[table] = json.dumps(named).encode()
    own["K/4D"] = json.dumps({"table": table, "sha": hashlib.sha1(own[table]).hexdigest()}).encode()
    return {"own": own, "named": named}


GAME = world("9/EZ/E6", {"named": {}}, ["A/01", "A/02"])
M = world("9/MM/T1", GAME, ["B/01", "B/02", "Z/99"])
M2 = world("9/MM/T2", GAME, ["B/01", "B/03", "Z/99"])
S = world("9/BG/1X", M, ["3/AA", "X/YY", "S/01", "B/02"])       # (B/02: one of the mod's files replaced, not only K/4D)
C = world("9/BG/1X", M, ["9/9R/EI", "T/01"])


def whole(usr):
    def get(rel):
        with open(os.path.join(usr, "PDIPFS", *rel.split("/")), "rb") as f:
            return f.read()
    try:
        toc = json.loads(get("K/4D"))
        t = get(toc["table"])
        if hashlib.sha1(t).hexdigest() != toc["sha"]:
            return "the table %s isn't the one K/4D is for" % toc["table"]
        for rel, sha in json.loads(t).items():
            if hashlib.sha1(get(rel)).hexdigest() != sha:
                return "%s isn't what the table says" % rel
    except (OSError, ValueError) as e:
        return "K/4D names something that isn't there: %s" % str(e)[:150]
    return ""


def put(path, data):
    os.makedirs(os.path.dirname(path), exist_ok=True)
    with open(path, "wb") as f:
        f.write(data)


def sfo(path, keys):
    kt = dt = idx = b""
    for k in sorted(keys):
        v = keys[k].encode() + b"\0"
        m = (len(v) + 3) // 4 * 4
        idx += struct.pack("<HHIII", len(kt), 0x0204, len(v), m, len(dt))
        kt += k.encode() + b"\0"
        dt += v.ljust(m, b"\0")
    kt = kt.ljust((len(kt) + 3) // 4 * 4, b"\0")
    a = 20 + len(idx)
    put(path, b"\0PSF" + struct.pack("<IIII", 0x101, a, a + len(kt), len(keys)) + idx + kt + dt)


def zipped(files, links=()):
    b = io.BytesIO()
    with zipfile.ZipFile(b, "w", zipfile.ZIP_DEFLATED) as z:
        for n, data in files.items():
            i = zipfile.ZipInfo(n)
            i.filename = n                              # (as it is: ZipInfo would mend a backslash on Windows)
            i.compress_type = zipfile.ZIP_DEFLATED
            i.external_attr = (0o120777 if n in links else 0o100644) << 16
            z.writestr(i, data)
    return b.getvalue()


def master(w, original=GAME):
    files = {"PDIPFS/" + r: b for r, b in w["own"].items()}
    files["PDIPFS_ORIGINAL/K/4D"] = original["own"]["K/4D"]
    files.update({CAM + "/PDIPFS/" + r: b for r, b in C["own"].items()})
    files["readme.txt"] = b"hello"
    return zipped(files)


def part(extra=None, links=()):
    return zipped(dict({"PDIPFS/" + r: b for r, b in S["own"].items()}, **(extra or {})), links)


def sound(inner, over, title=ID):
    return zipped({"GT5 Sound mod v9/EU %s/GT5 Sound mod.zip" % title: inner, "GT5 Sound mod v9/EU %s/GT5 Master mod.zip" % title: over,
                   "GT5 Sound mod v9/read me.txt": b"hello"})


def lied(data, name, real):
    """The zip with this entry's size given as less than it unpacks to."""
    with zipfile.ZipFile(io.BytesIO(data)) as z:
        i = z.getinfo(name)
    out = bytearray(data)
    struct.pack_into("<I", out, i.header_offset + 22, real)
    at = data.rfind(name.encode()) - 46
    assert data[at:at + 4] == b"PK\1\2"
    struct.pack_into("<I", out, at + 24, real)
    return bytes(out)


# ---- Running it ----------------------------------------------------------------------------------------------------
def usr_of(top):
    return os.path.join(top, "GT5", "hdd0", "game", ID, "USRDIR")


def run(top, *args):
    """The command as setup.sh gives it -> (exit code, what it said)."""
    argv, sys.argv = sys.argv, ["game_version.py", *args, "--gt5", os.path.join(top, "GT5")]
    out = io.StringIO()
    try:
        with contextlib.redirect_stdout(out):
            code = gv.main()
    finally:
        sys.argv = argv
    return code, out.getvalue()


def tree(top, but=()):
    """Every file under the made-up install -> its contents' sum; the lists without their date."""
    out = {}
    for d, _, names in os.walk(top):
        for n in names:
            p = os.path.join(d, n)
            with open(p, "rb") as f:
                b = f.read()
            if n.endswith("_installed.txt"):
                b = b"\n".join(x for x in b.splitlines() if not x.startswith(b"installed: "))
            rel = os.path.relpath(p, top).replace("\\", "/")
            if not any(x in rel for x in but):
                out[rel] = hashlib.sha1(b).hexdigest()
    return out


def differs(a, b):
    d = sorted(k for k in set(a) | set(b) if a.get(k) != b.get(k))
    return "" if not d else "%d files differ: %s" % (len(d), ", ".join(d[:4]))


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--work")
    a = ap.parse_args()
    work = tempfile.mkdtemp(prefix="gt5 add-ons ", dir=a.work)
    try:
        tests(work)
    finally:
        shutil.rmtree(work, ignore_errors=True)
    print("%d failed" % fails)
    return fails


def tests(work):
    zips = os.path.join(work, "zips")
    os.fsync = os.sync = lambda *a: None                # (hundreds of runs: whether the disk has it all can't be tested here)

    def a_zip(name, data):
        put(os.path.join(zips, name), data)
        return os.path.join(zips, name)
    mzip, mzip2 = a_zip(MOD + ".zip", master(M)), a_zip(MOD2 + ".zip", master(M2))
    szip = a_zip("GT5 Sound mod v9.zip", sound(part(), master(M)))

    def fresh(src, name="t"):
        d = os.path.join(work, name)
        shutil.rmtree(d, ignore_errors=True)
        shutil.copytree(src, d)
        return d
    G = os.path.join(work, "G")
    for r, b in GAME["own"].items():
        put(os.path.join(usr_of(G), "PDIPFS", *r.split("/")), b)
    for p in (os.path.join(G, "GT5", "hdd0", "game", ID), os.path.join(G, "GT5", "vfs", "PS3_GAME")):
        sfo(os.path.join(p, "PARAM.SFO"), {"APP_VER": "02.11", "TITLE_ID": ID})

    def ok(code, out, top, want=None, but=()):
        return "exit %d: %s" % (code, out[-300:]) if code else whole(usr_of(top)) or (want is not None and differs(want, tree(top, but)))

    def refused(code, out, says, top, want):
        return ("exit %d: %s" % (code, out[-300:]) if code != 2 or says.lower() not in out.lower() else "") or differs(want, tree(top))

    # ---- On, off, on again
    m = fresh(G, "M")
    r = run(m, "master-mod", mzip)
    lists = open(os.path.join(usr_of(m), "mod_installed.txt"), encoding="utf-8").read()
    expect("the Master Mod is put in, its version of the game noted, its add-on kept", ok(*r, m) or ("" if "\ngame: 2.11\n" in lists else lists) or
           ("" if os.path.isfile(os.path.join(usr_of(m), "mod_addons", CAM, "PDIPFS", "T", "01")) else "no add-on kept"))
    tm = tree(m)
    mc = fresh(m, "M+C")
    expect("the Debug Cam goes on", ok(*run(mc, "debug-cam"), mc) or ("" if gv.Game(os.path.join(mc, "GT5")).addon() == (CAM, False) else "not marked as on"))
    t = fresh(mc)
    expect("the Debug Cam is on already: nothing changes", ok(*run(t, "debug-cam", "on"), t, tree(mc)))
    expect("the Debug Cam off: the mod as it was", ok(*run(t, "debug-cam", "off"), t, tm))
    expect("off once more: nothing to change", ok(*run(t, "debug-cam", "off"), t, tm))
    ms = fresh(m, "M+S")
    r = run(ms, "sound-mod", szip)
    with open(os.path.join(usr_of(ms), "addon_installed.txt"), encoding="utf-8") as f:
        line = "addon: GT5_Sound_mod" in f.read().split("\n")               # (gt5_modfiles.cpp looks for this line)
    expect("the Sound mod goes on", ok(*r, ms) or ("" if line else "no line that names it"))
    expect("show names it", "" if "add-on:  the GT5 Sound mod" in run(ms, "show")[1] else "it doesn't")
    ts = tree(ms)
    m_s = fresh(ms, "M,s")
    expect("the Sound mod off: the mod as it was", ok(*run(m_s, "sound-mod", "off"), m_s, tm, ("mod_addons/" + SOUND,)))
    t = fresh(m_s)
    expect("the Sound mod on again, from what was kept", ok(*run(t, "sound-mod", "on"), t, ts))
    expect("its zip once more", ok(*run(t, "sound-mod", szip), t, ts))
    expect("the Debug Cam after it: one at a time", ok(*run(t, "debug-cam"), t, tree(mc), ("mod_addons/" + SOUND,)))
    expect("and the Sound mod after that, from its zip", ok(*run(t, "sound-mod", szip), t, ts))
    expect("the mod removed with an add-on on: the game's own files", ok(*run(t, "remove-mod"), t, tree(G)))
    t = fresh(ms)
    for n in ("addon_installed.txt", "mod_installed.txt"):              # the lists as Windows PowerShell writes them
        p = os.path.join(usr_of(t), n)
        with open(p, "rb") as f:
            b = f.read()
        put(p, b"\xef\xbb\xbf" + b.replace(b"\n", b"\r\n"))
    r = run(t, "sound-mod", "off")
    expect("put on under Windows, off here", ok(*r, t, tree(m, ("mod_installed.txt",)), ("mod_addons/" + SOUND, "mod_installed.txt")))
    t = fresh(ms)
    expect("a newer Master Mod over it: the Sound mod goes, and says so when asked for", ok(*run(t, "master-mod", mzip2), t) or
           refused(*run(t, "sound-mod", "on"), "isn't here yet", t, tree(t)) or refused(*run(t, "sound-mod", szip), "another version of the Master Mod", t, tree(t)))

    # ---- A mod that was put in before add-ons were kept: they come from its own zip
    bare = fresh(m, "bare")
    shutil.rmtree(os.path.join(usr_of(bare), "mod_addons"))
    t = fresh(bare)
    expect("no add-on kept and no zip: says what to do", refused(*run(t, "debug-cam"), "--remove-mod", t, tree(bare)))
    shutil.copy(mzip, os.path.join(t, "x"))
    put(os.path.join(t, "downloads", "mods", MOD + ".zip"), open(mzip, "rb").read())
    os.remove(os.path.join(t, "x"))
    expect("no add-on kept: taken from the mod's zip", ok(*run(t, "debug-cam"), t, tree(mc), ("downloads/",)))
    run(t, "debug-cam", "off")
    shutil.rmtree(os.path.join(usr_of(t), "mod_addons"))
    put(os.path.join(usr_of(t), "PDIPFS", "K", "4D"), b"{" + M["own"]["K/4D"][1:].replace(b"T1", b"T3"))
    expect("the installed files aren't the zip's: refused", refused(*run(t, "debug-cam"), "aren't the ones", t, tree(t)))

    # ---- What doesn't fit
    t = fresh(G)
    expect("no mod yet: the Debug Cam", refused(*run(t, "debug-cam"), "--master-mod", t, tree(G)))
    expect("no mod yet: the Sound mod", refused(*run(t, "sound-mod", szip), "Master Mod first", t, tree(G)))
    t = fresh(m)

    def no(name, z, says):
        expect(name, refused(*run(t, "sound-mod", z), says, t, tm))
    no("made over another Master Mod", a_zip("a.zip", sound(part(), master(M2))), "another version of the Master Mod")
    no("no part for this game", a_zip("a.zip", sound(part(), master(M), OTHER)), "no part for " + ID)
    no("one part alone", a_zip("GT5_Sound_mod_PDIPFS.zip", part()), "one part")
    no("the Master Mod's zip", mzip, "isn't the GT5 Sound mod")
    no("not a zip", a_zip("b.zip", b"hello" * 99), "couldn't be unpacked")
    no("not there", os.path.join(zips, "nothing.zip"), "Not found")
    no("half a zip", a_zip("b.zip", open(szip, "rb").read()[:-700]), "couldn't be unpacked")
    no("a part that isn't a zip", a_zip("b.zip", sound(b"hello" * 99, master(M))), "couldn't be unpacked")
    no("a part with nothing for the game", a_zip("b.zip", sound(zipped({"x": b""}), master(M))), "no game files")
    t = fresh(ms)
    sfo(os.path.join(t, "GT5", "hdd0", "game", ID, "PARAM.SFO"), {"APP_VER": "02.17", "TITLE_ID": ID})
    b = tree(t)
    expect("a game update went over the mod: nothing goes on", refused(*run(t, "debug-cam"), "made for 2.11", t, b))
    expect("and the Sound mod still comes off", ok(*run(t, "sound-mod", "off"), t))
    t = fresh(m_s)
    p = os.path.join(usr_of(t), "mod_installed.txt")
    text = open(p, encoding="utf-8").read()
    put(p, text.replace("+ ", "unfinished: on\n+ ", 1).encode())
    b = tree(t)
    expect("over half a mod: nothing goes on", refused(*run(t, "sound-mod", "on"), "half installed", t, b) or refused(*run(t, "sound-mod", szip), "half installed", t, b))

    # ---- A stranger's zip
    t = fresh(m)
    around = tree(work, ("zips/",))
    for bad in ("PDIPFS/../../../../../out.txt", "PDIPFS//etc/out.txt", "PDIPFS/C:/out.txt", "PDIPFS\\..\\..\\out.txt", "PDIPFS/a b", "PDIPFS/ab\n", "PDIPFS/K/4D/../../../x", "PDIPFS/\u00e4"):
        no("a name that leads elsewhere: " + ascii(bad), a_zip("c.zip", sound(part({bad: b"out"}), master(M))), "won't write")
    no("a link", a_zip("c.zip", sound(part({"PDIPFS/L/01": b"/etc/passwd"}, ("PDIPFS/L/01",)), master(M))), "won't write")
    inner = part({"PDIPFS/Z/ZZ": b"\0" * 3000000})
    no("a file that unpacks to more than it says", a_zip("c.zip", sound(lied(inner, "PDIPFS/Z/ZZ", 1000), master(M))), "couldn't be turned on")
    b = bytearray(part())
    with zipfile.ZipFile(io.BytesIO(bytes(b))) as z:
        i = z.getinfo("PDIPFS/X/YY")
    at = i.header_offset + 30 + len(i.filename)
    b[at:at + i.compress_size] = b"\xff" * i.compress_size
    no("a damaged file in the part", a_zip("c.zip", sound(bytes(b), master(M))), "couldn't be turned on")
    expect("nothing was written anywhere else", differs(around, tree(work, ("zips/",))))
    files = {"PDIPFS/" + r: b for r, b in M["own"].items()}
    files.update({"PDIPFS_ORIGINAL/K/4D": GAME["own"]["K/4D"], CAM + "/PDIPFS/../../../x": b"1", CAM + "/PDIPFS/T/01": b"1", "../PDIPFS/x": b"1", "Other/PDIPFS/A/9": b"1"})
    t = fresh(G)
    r = run(t, "master-mod", a_zip("d/" + MOD + ".zip", zipped(files)))
    expect("a Master Mod with an add-on that leads elsewhere: that one is left out", ok(*r, t) or
           ("" if os.listdir(os.path.join(usr_of(t), "mod_addons")) == ["Other"] else "kept: %s" % os.listdir(os.path.join(usr_of(t), "mod_addons"))))
    files["PDIPFS/L"] = b"/etc/passwd"
    t = fresh(G)
    expect("a Master Mod with a link", refused(*run(t, "master-mod", a_zip("d/" + MOD + ".zip", zipped(files, ("PDIPFS/L",)))), "won't write", t, tree(G)))

    # ---- No space
    usage, copy, sync, replace = shutil.disk_usage, shutil.copyfileobj, os.fsync, os.replace
    shutil.disk_usage = lambda p: usage(p)._replace(free=50 << 20)
    try:
        t = fresh(m_s)
        b = tree(t)
        expect("too little space: said before anything is written", refused(*run(t, "sound-mod", "on"), "free space", t, b) or
               refused(*run(t, "sound-mod", szip), "free space", t, b) or refused(*run(t, "debug-cam"), "free space", t, b))
        t = fresh(ms)
        expect("too little space: off works all the same", ok(*run(t, "sound-mod", "off"), t, tree(m_s)))
    finally:
        shutil.disk_usage = usage
    cases = [("the Sound mod's zip", m, ["sound-mod", szip], ts), ("the Sound mod on", m_s, ["sound-mod", "on"], ts), ("the Debug Cam over the Sound mod", ms, ["debug-cam"], None),
             ("the Sound mod off", ms, ["sound-mod", "off"], tree(m_s)), ("the Sound mod's zip again", ms, ["sound-mod", szip], ts)]
    left = ("PDIPFS_before_", "mod_switch.", "mod_addons/", "addon_installed.txt")
    tm_left = tree(m, left)
    t = fresh(mc)
    expect("tidy leaves an add-on alone that is on", ok(*run(t, "tidy"), t, tree(mc)))
    t = fresh(ms)
    link, os.link = os.link, lambda *x: (_ for _ in ()).throw(OSError(errno.EPERM, "no second names here"))
    try:
        expect("off on a disk where a file has one name only", ok(*run(t, "sound-mod", "off"), t, tree(m_s)))
    finally:
        os.link = link

    def fair(top):
        """The game is whole, or the add-on is marked as half on and only its other replaced file is of the wrong side."""
        why = whole(usr_of(top))
        return "" if why.startswith("B/02 isn't") and gv.Game(os.path.join(top, "GT5")).addon()[1] else why
    for name, start, args, want in cases:
        n, wrong = 0, []
        while True:
            n += 1
            seen = [0]

            def full(src, dst, length=0):
                seen[0] += 1
                if seen[0] >= n:                        # from here on every write fails, as on a full disk
                    dst.write(src.read(7))
                    raise OSError(errno.ENOSPC, "No space left on device")
                return copy(src, dst, length)
            t = fresh(start)
            shutil.copyfileobj = full
            try:
                code, out = run(t, *args)
            finally:
                shutil.copyfileobj = copy
            why = fair(t)
            if seen[0] < n:
                break
            if code != 2 or "Traceback" in out:
                why = why or "exit %d: %s" % (code, out[-200:])
            on, half = gv.Game(os.path.join(t, "GT5")).addon()
            if not why and not half:
                # either the mod alone or what was on before, to the byte
                why = differs(tree(m if not on else start, left), tree(t, left))
            r = run(t, *args)
            why = why or ok(*r, t, want)
            if why:
                wrong.append("write %d: %s" % (n, why))
        expect("%s on a disk that is full from write 1 to %d" % (name, n - 1), "%d wrong, %s" % (len(wrong), wrong[0]) if wrong else "")

    # ---- Stopped at every step
    class Cut(BaseException):
        pass
    real = {(o, n): getattr(o, n) for o, n in ((os, "replace"), (os, "remove"), (os, "fsync"), (os, "makedirs"), (shutil, "copyfileobj"), (shutil, "rmtree"))}
    for name, start, args, want in cases:
        n, wrong = 0, []
        while True:
            n += 1
            seen = [0]

            def stopped(f):
                def g(*x, **k):
                    seen[0] += 1
                    if seen[0] >= n:                    # (from here on: what tidies up after it is stopped too)
                        raise Cut()
                    return f(*x, **k)
                return g
            t = fresh(start)
            for (o, k), f in real.items():
                setattr(o, k, stopped(f))
            try:
                run(t, *args)
            except Cut:
                pass
            finally:
                for (o, k), f in real.items():
                    setattr(o, k, f)
            if seen[0] < n:
                break
            why = fair(t)
            on, half = gv.Game(os.path.join(t, "GT5")).addon()
            if on:                                      # play.sh's way while it is half on, else the player's
                u = fresh(t, "u")
                r = run(u, "tidy") if half else run(u, "sound-mod" if on == SOUND else "debug-cam", "off")
                why = why or ok(*r, u) or differs(tm_left, tree(u, left))
            r = run(t, *args)
            if r[0] and "isn't here yet" in r[1]:       # what was kept went with the old one; the zip puts it back
                r = run(t, "sound-mod", szip)
            why = why or ok(*r, t)
            if want is not None and not why:            # (what the very last step would have deleted may stay)
                got = tree(t, ("mod_switch.", "unpacking.zip", ".old/"))
                why = differs(want, {k: v for k, v in got.items() if k in want or "/PDIPFS_before_addon/" not in k})
            if why:
                wrong.append("step %d: %s" % (n, why))
        expect("%s stopped at each of %d steps" % (name, n - 1), "%d wrong, %s" % (len(wrong), wrong[0]) if wrong else "")


if __name__ == "__main__":
    sys.exit(min(main(), 100))
