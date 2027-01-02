#!/usr/bin/env python3
"""ppu_opt_check.py: is scripts/ppu_opt.cpp still the same as the Python files it follows? (for developers)

    python ppu_opt_check.py                                   says whether the sums in its head are those of the files
    python ppu_opt_check.py --write                           writes them (after the comparison below, not before)
    python ppu_opt_check.py --compare <program> <generated folder> [--natives ppu_natives.txt] [--reference <folder>]
        runs both on a lifted game and compares every file they write; --reference: a folder ppu_opt.py wrote already
    python ppu_opt_check.py --lines <program> <generated folder> [--change N]
        what both read out of every different line of a lifted game (and of N altered ones for each), side by side

A change to ppu_opt.py, ppu_native_patch.py or gen_ppu_leaf.py makes the build take the Python script, which is right but
takes minutes on every player's PC. So: the same change in ppu_opt.cpp, --compare and --lines on the releases at hand, --write.
"""
import hashlib
import os
import random
import re
import subprocess
import sys
import tempfile

HERE = os.path.dirname(os.path.abspath(__file__))
CPP = os.path.join(HERE, "ppu_opt.cpp")
FILES = {"ppu_opt.py": HERE, "ppu_native_patch.py": HERE, "gen_ppu_leaf.py": os.path.join(HERE, "..", "src", "native")}
NO_WINDOW = 0x08000000 if os.name == "nt" else 0


def sums():
    return {n: hashlib.sha1(open(os.path.join(d, n), "rb").read().replace(b"\r", b"")).hexdigest() for n, d in FILES.items()}


def compare(tool, gen, natives, ref):
    with tempfile.TemporaryDirectory(dir=os.path.dirname(os.path.abspath(gen))) as t:
        nat = ["--natives", natives] if natives else []
        a, b = os.path.join(t, "cpp"), ref or os.path.join(t, "py")
        subprocess.run([tool, gen, a, *nat, "--hot", os.path.join(HERE, "ppu_hot.txt")], check=True, creationflags=NO_WINDOW)
        if not ref:
            subprocess.run([sys.executable, os.path.join(HERE, "ppu_opt.py"), gen, b, *nat], check=True, creationflags=NO_WINDOW,
                           env={**os.environ, "PPU_OPT_STRICT": "1"})
        names = sorted({f for d in (a, b) for f in os.listdir(d) if f.startswith("ppu_recomp")})
        bad = [f for f in names if not all(os.path.exists(os.path.join(d, f)) for d in (a, b))
               or open(os.path.join(a, f), "rb").read() != open(os.path.join(b, f), "rb").read()]
        print("%d files, %d different%s" % (len(names), len(bad), ": " + ", ".join(bad[:6]) if bad else ""))
        return 1 if bad or not names else 0


def line_py(P, l):
    """What test_lines in ppu_opt.cpp prints for a line."""
    def hx(v):
        return "%x:%x " % (v >> 64, v & (1 << 64) - 1)
    u, d, w = P.eff(l)
    out = hx(u & P.ALL) + hx(u >> P.S) + hx(d) + hx(w)
    f = P.parse(0, [l], False)
    out += "%d " % (f.blocks[0][2] if f.blocks else -1)
    m = P.CMP.match(l)
    if m:
        out += "C%d%s " % (int(m[4]), m[1][0])
    if P.SC.match(l):
        out += "S "
    s = l
    for r, to in P.PLAIN:
        s = r.sub(to, s)
    return out + P.ren(l) + "\t" + s


def lines(tool, gen, change):
    import ppu_opt as P
    seen = set()
    for f in sorted(os.listdir(gen)):
        if re.fullmatch(r"ppu_recomp_\d+\.cpp", f):
            seen |= {x.strip() for x in open(os.path.join(gen, f), encoding="latin-1", newline="").read().replace("\r\n", "\n").split("\n")}
    # one line of each form, told by its text without the numbers, and with every register number class kept
    form = {}
    for x in seen:
        if x:
            form.setdefault(re.sub(r"0x[0-9A-Fa-f]+|\d+", "#", x), []).append(x)
    rnd, use = random.Random(1), []
    for k, v in sorted(form.items()):
        v.sort()
        use += v if len(v) <= 40 else rnd.sample(v, 40)
    pieces = sorted({y for x in use for y in re.findall(r"[A-Za-z_]\w*|0x[0-9A-Fa-f]+|\d+|->|<<|>>|[-+|&^=!<>]=|\s+|[^\w\s]", x)})
    made = []
    for x in use:
        t = re.findall(r"[A-Za-z_]\w*|0x[0-9A-Fa-f]+|\d+|->|<<|>>|[-+|&^=!<>]=|\s+|[^\w\s]", x)
        for _ in range(change):
            y = list(t)
            for _ in range(rnd.choice((1, 1, 2, 3))):
                i = rnd.randrange(len(y))
                how = rnd.random()
                if how < 0.35:
                    del y[i]
                elif how < 0.7:
                    y[i] = rnd.choice(pieces)
                elif how < 0.85:
                    y.insert(i, rnd.choice(pieces))
                else:
                    j = rnd.randrange(len(y))
                    y[i], y[j] = y[j], y[i]
                if not y:
                    break
            made.append("".join(y).strip())
    use = [x for x in use + made if x]
    with tempfile.TemporaryDirectory() as t:
        p = os.path.join(t, "lines.txt")
        open(p, "w", encoding="latin-1", newline="").write("\n".join(use) + "\n")
        got = subprocess.run([tool, "--lines", p], stdout=subprocess.PIPE, creationflags=NO_WINDOW).stdout.decode("latin-1").replace("\r\n", "\n").split("\n")[:-1]
    if len(got) != len(use):
        print("the program answered %d of %d lines" % (len(got), len(use)))
        return 1
    bad = left = 0
    for x, g in zip(use, got):
        if g.endswith("\x01"):            # it says so itself, and the build takes the script
            left += 1
            continue
        try:
            w = line_py(P, x)
        except (ValueError, IndexError, KeyError) as e:
            w = "raises %s" % type(e).__name__
        if w != g:
            bad += 1
            if bad <= 12:
                print("line  %s\n  py  %s\n  c++ %s" % (x, w, g))
    print("%d forms, %d lines (%d altered), %d left to the script by the program, %d different" % (len(form), len(use), len(made), left, bad))
    return 1 if bad else 0


def main():
    a = sys.argv[1:]
    if a[:1] == ["--compare"]:
        o = dict(zip(a[3::2], a[4::2]))
        return compare(a[1], a[2], o.get("--natives", ""), o.get("--reference", ""))
    if a[:1] == ["--lines"]:
        return lines(a[1], a[2], int(a[4]) if a[3:4] == ["--change"] else 0)
    s = open(CPP, encoding="utf-8", newline="").read()
    want, bad = sums(), 0
    for n, h in want.items():
        m = re.search(r"same as: %s ([0-9a-f]{40})" % re.escape(n), s)
        if m and m[1] != h:
            bad += 1
            print("%s has changed since ppu_opt.cpp was compared with it" % n)
        s = s[:m.start(1)] + h + s[m.end(1):]
    if a == ["--write"]:
        if bad:
            open(CPP, "w", encoding="utf-8", newline="").write(s)
        print("ppu_opt.cpp: %s" % ("sums written" if bad else "nothing to write"))
        return 0
    print("ppu_opt.cpp: %s" % ("the build takes the Python script" if bad else "the same as the Python files"))
    return 1 if bad else 0


if __name__ == "__main__":
    sys.exit(main())
