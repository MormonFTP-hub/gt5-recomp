"""Tests for add_texpack.py (setup.sh --textures): made-up packs in a folder of its own, deleted at the end.

  python test_add_texpack.py [--work DIR]
Prints "ok    <name>" or "FAIL  <name>  (why)"; the last line is "<n> failed"; the exit code is the number of failures.
"""
import argparse, contextlib, errno, io, os, shutil, struct, sys, tempfile, zipfile

HERE = os.path.dirname(os.path.abspath(__file__))
sys.dont_write_bytecode = True
sys.path.insert(0, os.path.dirname(HERE))
import add_texpack as tp

A, B, C = "0123456789ABCDEF.dds", "fedcba9876543210_menu.PNG", "00000000000000A1-road.dds"
fails = 0


def expect(name, why):
    """why: "" or None = it is as it should be."""
    global fails
    print("ok    " + name if not why else "FAIL  %s  (%s)" % (name, why), flush=True)
    fails += bool(why)


def put(path, data=b"x" * 100):
    os.makedirs(os.path.dirname(path), exist_ok=True)
    with open(path, "wb") as f:
        f.write(data)


def zipped(files, links=(), locked=False):
    b = io.BytesIO()
    with zipfile.ZipFile(b, "w", zipfile.ZIP_DEFLATED) as z:
        for n, data in files.items():
            i = zipfile.ZipInfo(n)
            i.filename = n
            i.compress_type = zipfile.ZIP_DEFLATED
            i.external_attr = (0o120777 if n in links else 0o100644) << 16
            z.writestr(i, data)
    out = bytearray(b.getvalue())
    if locked:                                          # the "has a password" bit of every entry
        at = 0
        while (at := out.find(b"PK\1\2", at)) >= 0:
            out[at + 8] |= 1
            at += 4
    return bytes(out)


def lied(data, name, real):
    with zipfile.ZipFile(io.BytesIO(data)) as z:
        i = z.getinfo(name)
    out = bytearray(data)
    struct.pack_into("<I", out, i.header_offset + 22, real)
    struct.pack_into("<I", out, data.rfind(name.encode()) - 46 + 24, real)
    return bytes(out)


def files(top):
    return sorted(os.path.relpath(os.path.join(d, n), top).replace("\\", "/") for d, _, names in os.walk(top) for n in names)


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--work")
    a = ap.parse_args()
    work = tempfile.mkdtemp(prefix="gt5 packs ", dir=a.work)
    try:
        tests(work)
    finally:
        shutil.rmtree(work, ignore_errors=True)
    print("%d failed" % fails)
    return fails


def tests(work):
    gt5, zips = os.path.join(work, "GT5"), os.path.join(work, "zips")
    tex = os.path.join(gt5, "textures")

    def run(what):
        argv, sys.argv = sys.argv, ["add_texpack.py", what, "--gt5", gt5]
        out = io.StringIO()
        try:
            with contextlib.redirect_stdout(out):
                code = tp.main()
        finally:
            sys.argv = argv
        return code, out.getvalue()

    def fresh():
        shutil.rmtree(gt5, ignore_errors=True)
        os.makedirs(gt5)

    def a_zip(name, data):
        put(os.path.join(zips, name), data)
        return os.path.join(zips, name)

    def gives(name, what, want, says=""):
        fresh()
        code, out = run(what)
        got = files(tex)
        expect(name, "exit %d: %s" % (code, out[-300:]) if code or says not in out else "" if got == sorted(want) else "got %s" % got[:8])

    def no(name, what, says):
        before = files(work)
        code, out = run(what)
        expect(name, "exit %d: %s" % (code, out[-300:]) if code != 2 or says not in out or "Traceback" in out else "" if files(work) == before else "files changed")

    # ---- What a pack looks like
    x = b"x" * 1000
    gives("a zip of pictures", a_zip("Road pack.zip", zipped({A: x, "sub/" + B: x, "readme.txt": x, "tool.exe": x, "odd.dds": x})),
          ["replace/Road pack/" + A, "replace/Road pack/sub/" + B, "replace/Road pack/readme.txt", "replace/Road pack/odd.dds"], "Added Road pack: 2 textures")
    gives("a zip with one folder at the top", a_zip("p.zip", zipped({"Pack v2/" + A: x, "Pack v2/cars/" + B: x, "__MACOSX/Pack v2/._" + A: x})), ["replace/p/" + A, "replace/p/cars/" + B])
    gives("a zip made on Windows, backslashes in it", a_zip("p.zip", zipped({"top\\a\\" + A: x, "top\\" + B: x})), ["replace/p/a/" + A, "replace/p/" + B])
    whole = {"replace/HD pack x2/" + A: x, "replace/HD pack x2/pack.txt": b"settings scale 2 only all upscaler builtin max 4096 tool GT5TexPack 4\r\n", "replace/Mine/" + B: x,
             "replace/" + C: x, "dump/" + A: x, "off/Old/" + C: x, "made/" + C: x}
    packs = ["replace/HD pack x2/" + A, "replace/HD pack x2/pack.txt", "replace/Mine/" + B]
    for n, data in whole.items():
        put(os.path.join(work, "win", "Textures", *n.split("/")), data)
    gives("the textures folder of another install: the packs in use there", os.path.join(work, "win", "Textures"), packs + ["replace/Textures/" + C])
    gives("its replace folder alone", os.path.join(work, "win", "Textures", "replace"), packs + ["replace/replace/" + C])
    gives("one pack's folder", os.path.join(work, "win", "Textures", "replace", "Mine"), ["replace/Mine/" + B])
    gives("the folder above it", os.path.join(work, "win"), packs + ["replace/win/" + C])
    gives("a zip of the textures folder", a_zip("t.zip", zipped({"textures/" + n: d for n, d in whole.items()})), packs + ["replace/t/" + C])
    gives("a zip of what is in it", a_zip("t.zip", zipped(whole)), packs + ["replace/t/" + C])
    gives("a zip of a whole GT5 folder", a_zip("t.zip", zipped({"gt5-recomp/GT5/TEXTURES/Replace/" + n[8:]: d for n, d in whole.items() if n.startswith("replace/")})), packs + ["replace/t/" + C])
    old = b"\xef\xbb\xbf# Made on this PC\r\nsettings scale 2 only all upscaler builtin max 4096 tool GT5TexPack 3\r\n"
    gives("a pack of an older launcher: says so", a_zip("o.zip", zipped({A: x, "pack.txt": old})), ["replace/o/" + A, "replace/o/pack.txt"], "Start the launcher on")
    fresh()
    put(os.path.join(gt5, "Textures", "REPLACE", "Mine", A))
    run(a_zip("p.zip", zipped({A: x})))
    expect("folders that are there in other capitals are used", "" if files(gt5) == ["Textures/REPLACE/Mine/" + A, "Textures/REPLACE/p/" + A] else "got %s" % files(gt5))

    # ---- On, off, list, twice
    fresh()
    p = a_zip("p.zip", zipped({A: x, B: x}))
    run(p)
    no("the same pack twice", p, "is there already")
    code, out = run("off")
    expect("off", out if code or files(tex) != ["off/p/" + A, "off/p/" + B] else "")
    no("the same pack while it is off", p, "GT5/textures/off/p")
    expect("list", "" if run("list")[1].startswith("off  p: 2 textures") else run("list")[1])
    code, out = run("off")
    expect("off twice", out if code or files(tex) != ["off/p/" + A, "off/p/" + B] else "")
    code, out = run("on")
    expect("on", out if code or files(tex) != ["replace/p/" + A, "replace/p/" + B] else "")
    put(os.path.join(tex, "off", "p", C))
    no("off with the same name in off: stays", "off", "Left where they are")
    no("this game's own folder", tex, "own textures folder")
    no("this game's own pack", os.path.join(tex, "replace", "p"), "own textures folder")

    # ---- What isn't one
    fresh()
    no("not there", os.path.join(work, "nothing.zip"), "Not found")
    no("a 7z", a_zip("p.7z", b"7z\xbc\xaf\x27\x1c" + x), "isn't a zip")
    no("no textures in it", a_zip("n.zip", zipped({"a.dds": x, "0123.png": x, "readme.txt": x})), "16 digits and letters")
    no("a password", a_zip("n.zip", zipped({A: x}, locked=True)), "password")
    no("an empty folder", os.path.join(work, "GT5"), "no textures in it")

    # ---- A stranger's zip
    for bad in ("../" + A, "/" + A, "a/../../" + A, "C:/" + A, "..\\..\\" + A, "a//" + A, "a/./" + A, "a\nb/" + A, "x" * 300 + "/" + A):
        no("a name that leads elsewhere: " + ascii(bad)[:40], a_zip("h.zip", zipped({B: x, bad: x})), "won't write")
    no("a link", a_zip("h.zip", zipped({A: x, B: b"/etc/passwd"}, (B,))), "won't write")
    os.makedirs(os.path.join(tex, "replace"))
    no("a file that unpacks to more than it says", a_zip("h.zip", lied(zipped({A: b"\0" * 3000000, B: x}), A, 1000)), "couldn't be copied")
    b = bytearray(zipped({A: os.urandom(500), B: x}))
    b[60:70] = b"0123456789"
    no("a damaged zip", a_zip("h.zip", bytes(b)), "couldn't be copied")
    b = bytearray(zipped({A: x}))
    b[8] = b[b.find(b"PK\1\2") + 10] = 9                # Windows' own way of packing big files
    no("packed in a way Python can't read", a_zip("h.zip", bytes(b)), "Unpack it first")
    try:
        os.symlink(os.path.join(work, "zips"), os.path.join(work, "win", "Textures", "replace", "Mine", "link"), True)
        os.symlink(a_zip("s", x), os.path.join(work, "win", "Textures", "replace", "Mine", C))
        gives("links in a folder stay out", os.path.join(work, "win", "Textures", "replace", "Mine"), ["replace/Mine/" + B])
        fresh()
        os.makedirs(os.path.join(work, "card"))
        os.makedirs(tex)
        os.symlink(os.path.join(work, "card"), os.path.join(tex, "replace"), True)
        run(p)
        expect("a replace folder that is a link to another disk", "" if files(os.path.join(work, "card")) == ["p/" + A, "p/" + B] else files(os.path.join(work, "card")))
    except OSError:
        print("      (links can't be made here: not looked at)")

    # ---- No space
    fresh()
    os.makedirs(os.path.join(tex, "replace"))
    usage, copy = shutil.disk_usage, shutil.copyfileobj
    shutil.disk_usage = lambda p: usage(p)._replace(free=400 << 20)
    try:
        no("too little space", p, "Not enough free space")
    finally:
        shutil.disk_usage = usage
    seen = [0]

    def full(src, dst, length=0):
        seen[0] += 1
        if seen[0] == 2:
            raise OSError(errno.ENOSPC, "No space left on device")
        return copy(src, dst, length)
    shutil.copyfileobj = full
    try:
        no("a disk that fills up on the way", p, "No space left")
    finally:
        shutil.copyfileobj = copy

    def stopped(src, dst, length=0):
        raise KeyboardInterrupt()
    shutil.copyfileobj = stopped
    try:
        no("Ctrl+C", p, "Stopped")
    finally:
        shutil.copyfileobj = copy


if __name__ == "__main__":
    sys.exit(min(main(), 100))
