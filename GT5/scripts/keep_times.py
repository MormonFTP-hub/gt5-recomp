"""keep_times.py: a re-lift that writes a file again with the same text gives it back its old time.

The re-lift (relift.ps1) writes the PPU chunks only when they change, but most of what else it makes is written
every time: the SPU job files (all 86 of them), the SPU programs, src/gen/spu_jobs.c, the HLE table, the two
setjmp chunks. Each rewrite gives a file a new time, and the build then compiles it again although its text is
the one it compiled before: an update that re-lifts recompiled every SPU file even when only one PPU chunk had
changed. This keeps the old time of every file whose text is the same as before the re-lift, so the build does
exactly what it would have done had the re-lift not touched it. A file whose text changed, or a new file, keeps
its new time and is compiled.

    python keep_times.py save      before the re-lift: the text (SHA-1), size and time of every lifted file
    python keep_times.py restore   after it succeeded: same text, old time back

Lifted files: GT5/generated, GT5/spu (all folders), GT5/src/gen. The record is GT5/build/gt5-keep-times.json;
without a build folder there is nothing to keep (nothing was compiled) and both do nothing.

Safe because: a file gets its old time back only when its bytes are the very ones it had then, and only when no
build has run since the record was made (the build's .ninja_log is the same file): the build's view of it is
then exactly what it was before. A re-lift that stopped part-way leaves the record, and the next one keeps the
older record (the times the last build saw) while no build has run in between.
Off unless GT5_KEEP_TIMES=1 (both do nothing otherwise) until it has been through real updates. Standard library only.
"""
import hashlib
import json
import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
GT5 = os.path.dirname(HERE)
BUILD = os.path.join(GT5, "build")
STATE = os.path.join(BUILD, "gt5-keep-times.json")
DIRS = ["generated", "spu", os.path.join("src", "gen")]


def sha1(path):
    h = hashlib.sha1()
    with open(path, "rb") as f:
        for b in iter(lambda: f.read(1 << 20), b""):
            h.update(b)
    return h.hexdigest()


def files():
    for d in DIRS:
        top = os.path.join(GT5, d)
        stack = [top]
        while stack:
            cur = stack.pop()
            try:
                it = list(os.scandir(cur))
            except OSError:
                continue
            for e in it:
                if e.is_dir(follow_symlinks=False):
                    stack.append(e.path)
                elif e.is_file(follow_symlinks=False):
                    yield os.path.relpath(e.path, GT5), e.stat()


def log_mark():
    """The build log's size and time: changed when a build ran."""
    try:
        st = os.stat(os.path.join(BUILD, ".ninja_log"))
        return [st.st_size, st.st_mtime_ns]
    except OSError:
        return None


def load():
    try:
        with open(STATE, encoding="utf-8") as f:
            return json.load(f)
    except (OSError, ValueError):
        return None


def save():
    if not os.path.isdir(BUILD):
        return 0
    mark = log_mark()
    old = load()
    # A record left by a re-lift that didn't finish still holds the times the last build saw: keep its entries
    # while no build has run since it was made.
    keep = old["files"] if old and old.get("log") == mark else {}
    rec = dict(keep)
    n = 0
    for rel, st in files():
        if rel in rec:
            continue
        rec[rel] = [st.st_size, st.st_mtime_ns, sha1(os.path.join(GT5, rel))]
        n += 1
    tmp = STATE + ".tmp"
    with open(tmp, "w", encoding="utf-8") as f:
        json.dump({"log": mark, "files": rec}, f)
    os.replace(tmp, STATE)
    print(f"keep_times: {len(rec)} lifted file(s) noted before the re-lift"
          + (f" ({len(keep)} kept from the re-lift that didn't finish)" if keep else ""))
    return 0


def restore():
    rec = load()
    if rec is None:
        return 0
    if rec.get("log") != log_mark():
        # A build ran since the record was made: its times are no longer the ones that build saw.
        os.remove(STATE)
        print("keep_times: a build ran since the record was made; nothing restored")
        return 0
    same = changed = new = 0
    seen = set()
    for rel, st in files():
        seen.add(rel)
        old = rec["files"].get(rel)
        if old is None:
            new += 1
            continue
        size, mtime, digest = old
        if st.st_mtime_ns == mtime:
            same += 1                      # not written again (or written with its time kept)
            continue
        p = os.path.join(GT5, rel)
        if st.st_size == size and sha1(p) == digest:
            os.utime(p, ns=(st.st_atime_ns, mtime))
            same += 1
        else:
            changed += 1
    os.remove(STATE)
    print(f"keep_times: {same} lifted file(s) the same as before (their build is kept), "
          f"{changed} changed, {new} new, {len(set(rec['files']) - seen)} gone")
    return 0


def main():
    if os.environ.get("GT5_KEEP_TIMES", "0").strip() != "1":
        return 0
    cmd = sys.argv[1] if len(sys.argv) > 1 else ""
    if cmd == "save":
        return save()
    if cmd == "restore":
        return restore()
    print(__doc__)
    return 2


if __name__ == "__main__":
    sys.exit(main())
