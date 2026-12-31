"""disc_copies.py on a made-up folder: copies go; updates, mods, changed files and links stay. Exit 0 = all right."""
import json
import os
import shutil
import subprocess
import sys
import tempfile

TOOL = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "disc_copies.py")
bad = 0


def check(what, good):
    global bad
    bad += not good
    print("  %s %s" % ("ok   " if good else "WRONG", what))


def run(root, what):
    r = subprocess.run([sys.executable, "-B", TOOL, what, "--game", root], capture_output=True, text=True, encoding="utf-8")
    return r.returncode, r.stdout


def main():
    top = tempfile.mkdtemp(prefix="gt5_copies_")
    try:
        usr = os.path.join(top, "hdd0", "game", "BCES00569", "USRDIR")
        disc = os.path.join(top, "vfs", "PS3_GAME", "USRDIR", "GT.VOL")
        os.makedirs(os.path.dirname(disc))
        t0 = 1_790_000_000

        def put(rel, size=100, mark=0, late=0, marked=True):
            p, m = (os.path.join(usr, d, *rel.split("/")) for d in ("PDIPFS", "PDIPFS_bdmark"))
            os.makedirs(os.path.dirname(p), exist_ok=True)
            with open(p, "wb") as f:
                f.truncate(size)
            os.utime(p, (t0 + late, t0 + late))
            if marked:
                os.makedirs(os.path.dirname(m), exist_ok=True)
                with open(m, "wb") as f:
                    f.truncate(mark)
                os.utime(m, (t0, t0))
            return p

        go = [put("9/22"), put("9/8M/85", 5000, late=3), put("5W/WY", 40 << 20, late=45), put("A/B/C/D", 1)]
        stay = [put("K/4D", marked=False), put("K/22"), put("5/UP", 700, marked=False), put("K/YQ", 228863, late=1953), put("9/MOD", 300, late=1), put("9/ADD", 300), put("7/OLD", 10, late=-400), put("7/ODD", 10, mark=4)]
        with open(os.path.join(usr, "mod_installed.txt"), "w", encoding="utf-8") as f:
            f.write("# list\nmod: X\n+ 9/MOD\n* K/4D\n")
        with open(os.path.join(usr, "addon_installed.txt"), "w", encoding="utf-8") as f:
            f.write("+ 9/add\n")
        lone = os.path.join(usr, "PDIPFS_bdmark", "5", "KV")
        os.makedirs(os.path.dirname(lone), exist_ok=True)
        open(lone, "wb").close()
        os.makedirs(os.path.join(top, "hdd0", "game", "OTHER", "USRDIR", "PDIPFS"))
        root = os.path.join(top, "hdd0", "game")
        want = sum(os.path.getsize(p) for p in go)

        code, out = run(root, "delete")
        check("without the disc's data nothing is a copy", code == 0 and all(map(os.path.exists, go + stay)))
        with open(disc, "wb") as f:
            f.write(b"x")
        code, out = run(root, "look")
        check("look: what there is", code == 0 and json.loads(out) == {"ok": True, "files": len(go), "bytes": want})
        check("look deletes nothing", all(map(os.path.exists, go + stay)))
        code, out = run(root, "delete")
        check("delete", code == 0 and "4 of 4 files" in out)
        check("the copies are gone, and their marks", not any(os.path.exists(p) or os.path.exists(p.replace("PDIPFS", "PDIPFS_bdmark")) for p in go))
        for p in stay:
            check("%s stays" % os.path.relpath(p, os.path.join(usr, "PDIPFS")).replace("\\", "/"), os.path.exists(p))
        code, out = run(root, "look")
        check("and then there is nothing", code == 0 and json.loads(out)["files"] == 0)
        if os.name == "nt":
            p = put("9/HELD")
            with open(p, "rb"):
                code, out = run(root, "delete")
            check("one in use stays, and it says so", code == 1 and os.path.exists(p) and "in use" in out)
        code, out = run(os.path.join(top, "nothing"), "look")
        check("no such folder", code == 0 and json.loads(out)["files"] == 0)
        check("anything else: the help", run(root, "x")[0] == 2)
    finally:
        shutil.rmtree(top, ignore_errors=True)
    print("%d WRONG" % bad if bad else "all right")
    return 1 if bad else 0


if __name__ == "__main__":
    sys.exit(main())
