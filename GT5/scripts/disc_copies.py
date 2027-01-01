#!/usr/bin/env python3
"""The game's second copy of itself (GT5/hdd0/game/<ID>/USRDIR/PDIPFS): up to 8 GB that the port no longer needs.

A PS3 reads a disc slowly, so the game copied each file it read to the hard disk. The port doesn't do that any more
(src/gt5_disccopy.cpp); this takes away what older versions copied.

    disc_copies.py look      how much there is
    disc_copies.py delete    delete it

The same folder holds updates and mods, and they stay. The game keeps an empty file of the same name in PDIPFS_bdmark for each file it
copied from the disc: only those are taken, and only while they are as old as their mark. What was put over one later, by an update or a
mod, is newer and stays, and so does K, the lists of the game's files. Every file taken is still in the game's own data (vfs/PS3_GAME). Nothing is followed out of the folder."""
import json
import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
SLOW = 1 << 20      # bytes a second the slowest disk still writes: the mark is made first, a big file is finished later


def folders(game):
    try:
        ids = sorted(os.listdir(game))
    except OSError:
        return
    for i in ids:
        usr = os.path.join(game, i, "USRDIR")
        if os.path.isdir(os.path.join(usr, "PDIPFS")) and os.path.isdir(os.path.join(usr, "PDIPFS_bdmark")):
            yield usr


def listed(usr):
    """What the port's own lists say a mod put there."""
    out = set()
    for n in ("mod_installed.txt", "addon_installed.txt"):
        try:
            with open(os.path.join(usr, n), encoding="utf-8", errors="replace") as f:
                out.update(l[1:].strip().replace("\\", "/").strip("/").upper() for l in f if l[:1] in "+*")
        except OSError:
            pass
    return out


def copies(usr):
    """(file, mark, bytes) of each copy."""
    mods, todo = listed(usr), [""]
    marks, files = os.path.join(usr, "PDIPFS_bdmark"), os.path.join(usr, "PDIPFS")
    while todo:
        rel = todo.pop()
        try:
            with os.scandir(os.path.join(marks, rel)) as d:
                here = sorted(d, key=lambda e: e.name)
        except OSError:
            continue
        for e in here:
            r = rel + "/" + e.name if rel else e.name
            try:
                if e.is_dir(follow_symlinks=False):
                    if r.upper() != "K":
                        todo.append(r)
                    continue
                m = e.stat(follow_symlinks=False)
                path = os.path.join(files, *r.split("/"))
                f = os.lstat(path)
            except OSError:
                continue
            if m.st_size or r.upper() in mods or not os.path.isfile(path) or os.path.islink(path):
                continue
            if -10 <= f.st_mtime - m.st_mtime <= 10 + f.st_size / SLOW:
                yield path, e.path, f.st_size


def main(args):
    game = os.path.join(HERE, "..", "hdd0", "game")
    if "--game" in args:
        i = args.index("--game")
        game = args[i + 1]
        del args[i:i + 2]
    if args not in (["look"], ["delete"]):
        print(__doc__)
        return 2
    disc = os.path.join(os.path.normpath(os.path.join(game, "..", "..")), "vfs", "PS3_GAME", "USRDIR", "GT.VOL")      # (hdd0 can be a link) everything taken is still in there
    all_ = [c for usr in folders(game) for c in copies(usr)] if os.path.isfile(disc) and os.path.getsize(disc) else []
    size = sum(c[2] for c in all_)
    if args == ["look"]:
        print(json.dumps({"ok": True, "files": len(all_), "bytes": size}))
        return 0
    gone = kept = 0
    for n, (path, mark, b) in enumerate(all_, 1):
        try:
            os.remove(path)          # the mark goes last: a mark without a file is nothing to the game, and this finds the rest again
            gone += b
            os.remove(mark)
        except OSError:
            kept += os.path.exists(path)
        if n % 50 == 0 or n == len(all_):
            print("%d of %d files" % (n, len(all_)), flush=True)
    print("%.1f GB deleted%s" % (gone / 1e9, ", %d files are in use and stay" % kept if kept else ""))
    return 1 if kept else 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
