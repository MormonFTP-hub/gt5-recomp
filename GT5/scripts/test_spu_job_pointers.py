#!/usr/bin/env python3
"""Does every function pointer the SPU jobs build lead to translated code?

    python GT5/scripts/test_spu_job_pointers.py <EBOOT.elf> <folder of the translated jobs: GT5/spu/jobs>

The game's files are not in the repository: name an executable and the jobs translated from it. Nothing is written.

A job puts the address of a function together as `ila $rX, <offset> ; a $rY, $rX, <code base>` and calls it later through a table.
Nothing in the job branches there, so find_spu_functions.py doesn't see the function, and the any-address form has a hole there as
well. The interpreter then runs it, some eight times slower; only "[spu-static] ... no lifted entry" in the log says so. What this
finds goes into spu_more_entries.txt. Of the addresses made that way those count that nothing falls into and that start with code.
Exit 0: every one has a function of its own.
"""
import re
import struct
import sys
from pathlib import Path

sys.dont_write_bytecode = True
sys.path.insert(0, str(Path(__file__).resolve().parent))
import lift_spu_jobs as L      # noqa: E402

BASE = L.WWS_BASE
NOPS = (0x00200000, 0x4020007F, 0)


def pointers(blob):
    n = len(blob) // 4
    w = struct.unpack(f">{n}I", blob[:n * 4])
    found = set()
    for i, x in enumerate(w):
        if x >> 25 != 0x21:                                  # ila
            continue
        reg, at = x & 127, (x >> 7 & 0x3FFFF) + BASE
        if at & 3 or not BASE + 0x30 <= at < BASE + 4 * n:
            continue
        for y in w[i + 1:i + 120]:
            if y >> 21 == 0x0C0 and reg in (y >> 14 & 127, y >> 7 & 127):        # a
                found.add(at)
                break
            if y >> 25 == 0x21 and y & 127 == reg:
                break
    out = []
    for at in sorted(found):
        k = (at - BASE) // 4
        before = k - 1
        while before >= 0 and w[before] in NOPS:
            before -= 1
        p = w[before] if before >= 0 else 0
        if p >> 21 != 0x1A8 and p >> 23 not in (0x64, 0x60):                     # bi, br, bra: nothing falls into it
            continue
        if any(x >> 21 == 0 for x in w[k:k + 2]) or w[k] == 0xFFFFFFFF:          # stop: numbers, no code
            continue
        if all(32 <= c < 127 for c in blob[4 * k:4 * k + 8]):                    # a text
            continue
        out.append(at)
    return out


def main():
    eboot, jobs = Path(sys.argv[1]), Path(sys.argv[2])
    L.EBOOT = eboot
    missing = seen = 0
    for name, ea, entry, code, blob in L.name_jobs(L.wws_jobs()):
        src = jobs / name / "spu_recomp.c"
        want = pointers(blob)
        if not want:
            continue
        if not src.exists():
            print(f"{name}: not among the translated jobs")
            missing += 1
            continue
        have = {int(a, 16) for a in re.findall(r"^\s*\{\s*0x([0-9A-Fa-f]+)u?,\s*\w*spu_func_", src.read_text(encoding="utf-8"), re.M)}
        gone = [a for a in want if a not in have]
        seen += len(want)
        missing += len(gone)
        if gone:
            print(f"{name}: " + " ".join(f"{a:08X}" for a in gone))
    print(f"{seen} function pointers, {missing} without a translated function")
    return missing != 0


if __name__ == "__main__":
    sys.exit(main())
