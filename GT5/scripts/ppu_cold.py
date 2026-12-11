"""ppu_cold.py: headers that mark the lifted PPU functions no profile saw run as optnone (GT5_PPU_HOT_LIST, opt-in).

    python ppu_cold.py <hot list>[;<hot list>...] <generated dir> <out dir>

A hot list is any text naming functions as func_XXXXXXXX (prof.ps1 + profsym.py output, a hand-made list): every
name in it is hot. Kept at -O2, exactly as without this: the hot functions and every function a hot one calls
directly (inlining a callee into a hot caller is where much of -O2's speed comes from). Every other function
defined in a lifted file is cold: <out dir>/<file>.h redeclares it with __attribute__((optnone)), and CMake
force-includes that header into that file alone (/FI), so the file's own text is untouched. Headers are written
only when they change. Prints "<cold> of <all> lifted functions without optimisation (<hot> hot, <callees> their
callees)". Refuses (exit 2) a list naming fewer than 200 lifted functions: a short or wrong list would leave
nearly the whole game unoptimised. Standard library only.
"""
import os
import re
import sys

DEF = re.compile(r"^void func_([0-9A-F]{8})\(ppu_context\* ctx\) \{", re.M)
CALL = re.compile(r"\bfunc_([0-9A-F]{8})\(")
NAME = re.compile(r"func_([0-9A-Fa-f]{8})")
MIN_HOT = 200


def write_if_changed(path, text):
    try:
        with open(path, encoding="utf-8", newline="") as f:
            if f.read() == text:
                return
    except OSError:
        pass
    tmp = path + ".tmp"
    with open(tmp, "w", encoding="utf-8", newline="") as f:
        f.write(text)
    os.replace(tmp, path)


def main():
    if len(sys.argv) != 4:
        print(__doc__)
        return 2
    lists, gdir, out = sys.argv[1].split(";"), sys.argv[2], sys.argv[3]
    hot = set()
    for p in lists:
        with open(p, encoding="utf-8", errors="replace") as f:
            hot.update(m.upper() for m in NAME.findall(f.read()))
    chunks = sorted(n for n in os.listdir(gdir) if re.fullmatch(r"ppu_recomp_\d+\.cpp", n))
    defs = {}          # chunk -> [address]
    callees = set()
    known = set()
    for n in chunks:
        with open(os.path.join(gdir, n), encoding="latin-1", newline="") as f:
            text = f.read()
        ms = list(DEF.finditer(text))
        defs[n] = [m.group(1) for m in ms]
        known.update(defs[n])
        for i, m in enumerate(ms):
            if m.group(1) in hot:
                end = ms[i + 1].start() if i + 1 < len(ms) else len(text)
                callees.update(CALL.findall(text, m.end(), end))
    named = hot & known
    if len(named) < MIN_HOT:
        print(f"the hot list names {len(named)} lifted function(s); at least {MIN_HOT} are needed")
        return 2
    keep = named | (callees & known)
    os.makedirs(out, exist_ok=True)
    cold_n = 0
    for n in chunks:
        cold = [a for a in defs[n] if a not in keep]
        cold_n += len(cold)
        lines = ["/* ppu_cold.py (GT5_PPU_HOT_LIST): the functions of %s no profile saw run, without optimisation. */" % n,
                 '#include "ppu_recomp.h"']
        lines += ["__attribute__((optnone)) void func_%s(ppu_context* ctx);" % a for a in cold]
        write_if_changed(os.path.join(out, n.replace(".cpp", ".h")), "\n".join(lines) + "\n")
    print(f"{cold_n} of {len(known)} lifted functions without optimisation ({len(named)} hot, "
          f"{len(keep) - len(named)} their callees)")
    return 0


if __name__ == "__main__":
    sys.exit(main())
