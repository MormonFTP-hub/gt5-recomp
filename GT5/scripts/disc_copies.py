#!/usr/bin/env python3
"""What an install holds that the port no longer needs: first of all the game's second copy of itself
(GT5/hdd0/game/<ID>/USRDIR/PDIPFS), up to 8 GB.

A PS3 reads a disc slowly, so the game copied each file it read to the hard disk. The port doesn't do that any more
(src/gt5_disccopy.cpp); this takes away what older versions copied.

    disc_copies.py look             how much there is
    disc_copies.py delete           delete the second copy
    disc_copies.py delete <word>    updates   the game updates downloaded for a change of version (downloads/game-updates)
                                    mod       the Master Mod's downloaded zip (downloads/mods)
                                    package   the disc's own update package (vfs/PS3_GAME/INSDIR/DATA000.PKG), which the game never opens
                                    launchers launchers of earlier versions
Updates and the mod stay as they are in the game; their files are downloaded again when one changes the version or installs the mod anew.

The same folder holds updates and mods, and they stay. The game keeps an empty file of the same name in PDIPFS_bdmark for each file it
copied from the disc: only those are taken, and only while they are as old as their mark. What was put over one later, by an update or a
mod, is newer and stays, and so does K, the lists of the game's files. Every file taken is still in the game's own data (vfs/PS3_GAME). Nothing is followed out of the folder."""
import json
import os
import re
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


def plain(folder, pattern):
    """(file, bytes) of the files of these names right in this folder; no folders, no links."""
    out = []
    try:
        with os.scandir(folder) as d:
            for e in sorted(d, key=lambda e: e.name):
                if re.fullmatch(pattern, e.name, re.I) and e.is_file(follow_symlinks=False):
                    out.append((e.path, e.stat(follow_symlinks=False).st_size))
    except OSError:
        pass
    return out


def inside(folder, base):
    """A link on the way would lead out of the install, into the player's own copy of the disc for instance."""
    true = lambda p: os.path.normcase(os.path.realpath(p))
    return true(folder).startswith(os.path.join(true(base), ""))           # (a drive's root ends with one already)


def needed(gt5):
    """The zips that installed mods still need: an older version didn't keep the mod's add-ons (its debug camera)."""
    out = set()
    game = os.path.join(gt5, "hdd0", "game")
    for i in os.listdir(game) if os.path.isdir(game) else []:
        usr = os.path.join(game, i, "USRDIR")
        try:
            with open(os.path.join(usr, "mod_installed.txt"), encoding="utf-8-sig", errors="replace") as f:
                names = [x[4:].strip() for x in f if x.startswith("mod:")]
        except OSError:
            continue
        kept = os.path.join(usr, "mod_addons")
        # (the Sound mod comes from a zip of its own: it says nothing about the other mod's)
        if not (os.path.isdir(kept) and any(os.path.isfile(os.path.join(kept, a, "from.txt")) for a in os.listdir(kept) if a != "GT5_Sound_mod")):
            out.update(n.lower() + ".zip" for n in names)
    return out


def more(gt5, disc):
    """What else there is: word -> files."""
    base = os.path.dirname(gt5)
    here = lambda pattern, *where: plain(os.path.join(*where), pattern) if inside(os.path.join(*where), base) else []
    keep = needed(gt5)
    return {
        "updates": here(r".+\.pkg(\.part|part)?", base, "downloads", "game-updates"),
        "mod": [f for f in here(r".*Master_Mod_.*\.zip(\.part)?", base, "downloads", "mods") if os.path.basename(f[0]).lower() not in keep],
        "package": here(r"DATA\d{3}\.PKG", gt5, "vfs", "PS3_GAME", "INSDIR") if disc else [],
        "launchers": plain(base, r"GT5(Launcher|CourseMaker|Link)(\.v[\d.]+\.exe|\.exe\.old\d*)"),
    }


def delete(files):
    gone = kept = 0
    for path, b in files:
        try:
            os.remove(path)
            gone += b
        except OSError:
            kept += 1
    print("%.1f GB deleted%s" % (gone / 1e9, ", %d files are in use and stay" % kept if kept else ""))
    return 1 if kept else 0


def main(args):
    game = os.path.join(HERE, "..", "hdd0", "game")
    if "--game" in args:
        i = args.index("--game")
        game = args[i + 1]
        del args[i:i + 2]
    words = ("updates", "mod", "package", "launchers")
    if args not in (["look"], ["delete"]) and not (len(args) == 2 and args[0] == "delete" and args[1] in words):
        print(__doc__)
        return 2
    gt5 = os.path.abspath(os.path.join(game, "..", ".."))                # (hdd0 can be a link)
    vol = os.path.join(gt5, "vfs", "PS3_GAME", "USRDIR", "GT.VOL")       # every copy taken is still in there
    disc = os.path.isfile(vol) and os.path.getsize(vol) > 0
    if len(args) == 2:
        return delete(more(gt5, disc)[args[1]])
    all_ = [c for usr in folders(game) for c in copies(usr)] if disc else []
    size = sum(c[2] for c in all_)
    if args == ["look"]:
        print(json.dumps({"ok": True, "files": len(all_), "bytes": size, "more": {w: sum(b for _, b in f) for w, f in more(gt5, disc).items()}}))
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
