#!/usr/bin/env python3
"""Translate a few SPU jobs once more, with the functions scripts/spu_more_entries.txt names.

    python GT5/scripts/spu_more_entries.py        CMake runs it before every configuration; nothing to do is a matter of milliseconds

spu_static_entries.txt is part of the fingerprint (lift_stamp.py) that says whether the game has to be translated again: a line more there, and
every PC translates all of it at the next update. These functions are a small part of nine jobs. So they have a list of their own, and only the
jobs in it are translated again, after the translation that is there. spu/jobs/<job>_more.txt says what was done and to which files: a new
translation of the game makes the files new, and this runs again.

Whatever goes wrong, the job stays as it was (the interpreter then runs those functions, as before) and the build goes on.
"""
import concurrent.futures
import hashlib
import locale
import os
import re
import shutil
import sys
from pathlib import Path

sys.dont_write_bytecode = True
sys.path.insert(0, str(Path(__file__).resolve().parent))
import lift_spu_jobs as L      # noqa: E402

LIST = L.ROOT / "scripts" / "spu_more_entries.txt"
FILES = ("spu_recomp.c", "spu_anyaddr.c")


def wanted():
    jobs = {}
    for ln in LIST.read_text(encoding="utf-8").splitlines():
        p = ln.split("#", 1)[0].split()
        if len(p) >= 2 and re.fullmatch(r"w[0-9A-F]{8}", p[0]) and re.fullmatch(r"[0-9A-Fa-f]{1,8}", p[1]):
            jobs.setdefault(p[0], set()).add(int(p[1], 16))
    return jobs


def mark(name, addrs, folder):
    h = hashlib.sha1(",".join(f"{a:X}" for a in sorted(addrs)).encode())
    for f in FILES:
        h.update((folder / f).read_bytes())
    return h.hexdigest()


def put_in(files, folder):
    """All of a job's files or none: a file that is held (a virus scanner) must not leave new code beside old."""
    was = {f.name: (folder / f.name).read_bytes() if (folder / f.name).exists() else None for f in files}
    done = []
    try:
        for f in files:
            os.replace(f, folder / f.name)
            done.append(f.name)
    except OSError:
        for n in done:
            (folder / n).unlink() if was[n] is None else (folder / n).write_bytes(was[n])
        raise


def main():
    jobs, out = wanted(), L.OUT
    there = {n: a for n, a in jobs.items() if all((out / n / f).exists() for f in FILES)}
    note = {n: out / f"{n}_more.txt" for n in there}
    due = {n: a for n, a in there.items() if not note[n].exists() or note[n].read_text(encoding="ascii").strip() != mark(n, a, out / n)}
    if not due:
        return
    try:
        chr(0x2014).encode(locale.getpreferredencoding(False))
    except UnicodeEncodeError:
        os.environ["PYTHONUTF8"] = "1"                 # as relift.ps1: Japanese Windows' code page lacks a sign the generated comments have
    plain, work = L.static_entries, out.parent / "jobs_more"

    def entries(image, blob=None):
        have = plain(image, blob)
        addrs = set(due.get(image, ())) | ({int(a, 16) for a in have[1].split(",")} if have else set())
        return ["--entries", ",".join(hex(a) for a in sorted(addrs))]

    def again(job):
        name = job[0]
        try:
            L.lift_wws(job)
            m = mark(name, due[name], work / name)
            put_in(sorted((work / name).iterdir()), out / name)
            note[name].write_text(m + "\n", encoding="ascii")
            return name, None
        except (Exception, SystemExit) as e:           # noqa: BLE001
            return name, str(e) or type(e).__name__

    shutil.rmtree(work, ignore_errors=True)
    work.mkdir(parents=True)
    L.OUT, L.static_entries = work, entries
    try:
        with concurrent.futures.ThreadPoolExecutor(8) as ex:
            done = list(ex.map(again, [j for j in L.name_jobs(L.wws_jobs()) if j[0] in due]))
    finally:
        L.OUT, L.static_entries = out, plain
        shutil.rmtree(work, ignore_errors=True)
    print(f"{sum(1 for _, e in done if not e)} SPU jobs translated with {sum(len(due[n]) for n, e in done if not e)} functions more")
    for n, e in done:
        if e:
            print(f"{n} stays as it was: {e}", file=sys.stderr)


if __name__ == "__main__":
    try:
        main()
    except Exception as e:                             # noqa: BLE001
        print(f"spu_more_entries.py: {type(e).__name__}: {e}; the jobs stay as they are", file=sys.stderr)
