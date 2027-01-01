#!/usr/bin/env python3
"""Any car's engine in any other car, in a terminal: what the launcher's Engine swaps window does, for Linux and the Steam Deck.

    bash GT5/play.sh swap                      ideas, your swaps, and a question for the car
    bash GT5/play.sh swap "500 f 68" enzo      the Enzo's engine and gearbox in the Fiat 500 (any part of a name)
    bash GT5/play.sh swap list                 your swaps
    bash GT5/play.sh swap out "500 f"          that car as it was ("out all": every car)
    bash GT5/play.sh swap find skyline         the cars with that in their name

--own-gearbox and --own-sound let the car keep its gearbox or its sound.

It writes the mod the launcher writes, GT5/mods/engine-swap/mod.json, so a mods folder copied from or to Windows has the
same swaps. The weight goes with the engine: what an engine weighs is worked out from its size (ModCars.cs, EngineSwaps;
tests/test_engine_swap.py has both give the same numbers). The cars and their figures come from the lists the game writes
beside its first start, GT5/mods/car_facts.txt (src/gt5_carstats.cpp), the ideas from GT5/config/engine_ideas.txt.
"""
import argparse
import json
import os
import re
import sys
import unicodedata
from decimal import Decimal
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
NAME = "engine-swap"
SWITCH = "GT5_MOD_ENGINE_SWAP"
AGAIN = "bash GT5/play.sh swap"
NO_LISTS = "The game hasn't written its list of cars yet. Start it once, go to its main menu, then do this again."


class Fail(Exception):
    pass


# ---- the cars ---------------------------------------------------------------------------------------------------

def num(s):
    try:
        return float(s)
    except ValueError:
        return 0.0


def nice(label):
    """"_500_f_68" -> "500 F '68", while the game's own name isn't known (Cars.cs, Nice)."""
    w = [x for x in label.split("_") if x]
    if len(w) > 1 and w[-1] == "xx":
        w.pop()
    out = []
    for i, x in enumerate(w):
        if i and i == len(w) - 1 and re.fullmatch(r"\d\d", x):
            out.append("'" + x)
        else:
            out.append(x.upper() if len(x) <= 3 or re.search(r"\d", x) else x[0].upper() + x[1:])
    return " ".join(out) or label


def plain(s):
    """For comparing: small letters without accents."""
    return "".join(c for c in unicodedata.normalize("NFKD", s).casefold() if not unicodedata.combining(c))


def bare(s):
    return re.sub(r"[^\w\s]", "", s)


class Car:
    def __init__(self, label, full="", maker="", ps=0.0, kgfm=0.0, rpm=0.0, kg=0.0, drive="", size="", breath="", front=0.0):
        self.label, self.full, self.ps, self.kgfm, self.rpm, self.kg = label, full or nice(label), ps, kgfm, rpm, kg
        self.drive, self.size, self.breath, self.front = drive, size, breath, front
        if label.endswith("_std"):                               # the same car is there as a premium one
            self.full += " (standard)"
        s = plain(" ".join((self.full, maker, label.replace("_", " "))))
        self.find = " %s %s " % (s, bare(s))                     # "gt-r" and "gtr"


def rows(path):
    try:
        text = path.read_text(encoding="utf-8", errors="replace")
    except OSError:
        return []
    return [x.split("\t") for x in text.splitlines() if x.strip() and not x.startswith("#")]


def read_cars(gt5):
    """label -> Car, by name, from the lists in GT5/mods (Cars.cs, List). {}: there are none."""
    mods, cars = Path(gt5) / "mods", {}

    def take(c):
        if c.label and not c.label.endswith("_color_sample") and c.label not in cars:
            cars[c.label] = c
    for c in rows(mods / "car_facts.txt"):
        if len(c) >= 18:
            take(Car(c[0], c[2], c[4], num(c[8]), num(c[9]), num(c[10]), num(c[11]), c[12], c[14], c[17], num(c[20]) if len(c) > 20 else 0.0))
    for c in rows(mods / "car_specs.txt"):
        if len(c) >= 7:
            take(Car(c[0], ps=num(c[1]), kgfm=num(c[2]), rpm=num(c[3]), kg=num(c[4]), drive="" if c[6] == "?" else c[6]))
    key = {c: (plain(re.sub(r"^(19|20)\d\d ", "", c.full)), c.label) for c in cars.values()}
    return {c.label: c for c in sorted(cars.values(), key=key.get)}


def matches(cars, typed):
    """The cars with every word of what was typed in their name, at the start of its words if there are such cars; those
    that have it just as it was typed first. One alone when it is the whole name."""
    typed = typed.strip()
    if typed in cars:
        return [cars[typed]]
    words = plain(typed).split()
    if not words:
        return []
    hits = []
    for before in (" ", ""):
        hits = hits or [c for c in cars.values() if all(before + w in c.find or bare(w) and before + bare(w) in c.find for w in words)]
    so = " ".join(words)
    whole = [c for c in hits if plain(c.full) == so]
    return whole if len(whole) == 1 else sorted(hits, key=lambda c: " " + so + " " not in c.find)      # (sorted keeps the order by name)


# ---- what an engine weighs (ModCars.cs, EngineSwaps.Kilos and With) ----------------------------------------------

def kilos(c):
    m = re.match(r"([0-9.]+)(?:x([0-9]+))?", c.size)
    size = num(m.group(1)) if m else 0
    if m and m.group(2):
        size *= int(m.group(2)) * 1.5                            # a rotary is heavier than its chambers
    if size > 20:
        size /= 1000
    return 0 if size <= 0 else 90 * size ** 0.57 * (1.25 if c.breath in ("TURBO", "SuperCharger") else 1)


def with_engine(a, b, field):
    """a's weight, or how much of it is on the front wheels, with b's engine. None: as it was, or nobody knows."""
    was, now = kilos(a), kilos(b)
    if a.kg <= 0 or was <= 0 or now <= 0:
        return None
    more = round((now - was) / 5) * 5
    if not more:
        return None
    if field == "weight":
        return int(a.kg + more)
    if a.front <= 0:
        return None
    at = 30 if a.drive == "MR" else -10 if a.drive == "RR" else 90 if a.drive != "4WD" or a.front >= 48 else 30 if a.front >= 42 else -10
    front = round(max(20, min(80, (a.front * a.kg + at * more) / (a.kg + more))))
    return None if front == a.front else front


# ---- the mod (ModFile.cs) ----------------------------------------------------------------------------------------

def quote(s):
    return '"' + "".join("\\" + c if c in '"\\' else "\\u%04x" % ord(c) if c < " " else c for c in s) + '"'


def text_of(o, deep=0):
    """The file as one reads it: a line for each car."""
    if isinstance(o, dict):
        l = [quote(str(k)) + ": " + text_of(v, deep + 1) for k, v in o.items()]
        pad = " " * (2 * deep + 2)
        return "{}" if not l else "{" + ", ".join(l) + "}" if deep > 1 else "{\n" + pad + (",\n" + pad).join(l) + "\n" + " " * (2 * deep) + "}"
    if isinstance(o, list):
        return "[" + ", ".join(text_of(x, 9) for x in o) + "]"
    return "null" if o is None else quote(o) if isinstance(o, str) else ("true" if o else "false") if isinstance(o, bool) else str(o)


class Mod:
    def __init__(self, gt5):
        self.gt5 = Path(gt5)
        self.file = self.gt5 / "mods" / NAME / "mod.json"
        self.top = {}
        if self.file.is_file():
            try:
                self.top = json.loads(self.file.read_text(encoding="utf-8-sig"), parse_float=Decimal)
            except (OSError, ValueError):
                self.top = None
            if not isinstance(self.top, dict):                   # written by hand, a comma too many: never written over
                raise Fail("%s can't be read: there is a mistake in it. Correct or delete it first." % self.file)
        if not isinstance(self.top.get("cars"), dict):
            self.top["cars"] = {}
        self.cars = self.top["cars"]

    def of(self, label):
        v = self.cars.get(label)
        return v if isinstance(v, dict) else {}

    def get(self, label, field):
        v = self.of(label).get(field)
        return "" if v is None or isinstance(v, (dict, list)) else str(v)

    def set(self, label, field, value):
        d = self.of(label)
        if value in (None, ""):
            d.pop(field, None)
        else:
            d[field] = value
        if d:
            self.cars[label] = d
        else:
            self.cars.pop(label, None)

    def swapped(self):
        return [k for k in self.cars if self.of(k)]

    def put(self, cars, car, engine):
        """This engine and its gearbox in this car. A weight somebody typed stays."""
        a, b, old = cars[car], cars[engine], self.get(car, "engine")
        for f in ("weight", "front_weight"):
            auto = with_engine(a, cars[old], f) if old in cars else None
            if self.get(car, f) == ("" if auto is None else str(auto)):
                self.set(car, f, with_engine(a, b, f))
        self.set(car, "engine", engine)
        self.set(car, "gearbox", engine)

    def save(self):
        try:
            self._save()
        except OSError as e:
            raise Fail("%s: %s" % (self.file, e.strerror or e))

    def _save(self):
        if not self.cars and not set(self.top) - {"name", "description", "default", "cars"}:
            self.file.unlink(missing_ok=True)                    # nothing is changed any more: the mod goes
            if self.file.parent.is_dir() and not any(self.file.parent.iterdir()):
                self.file.parent.rmdir()
            return
        d = {"name": NAME, "description": "Made in the launcher.", "default": True}
        for k, v in self.top.items():
            if k != "name" and (k != "description" or isinstance(v, str) and v) and (k != "cars" or v):
                d[k] = v
        self.file.parent.mkdir(parents=True, exist_ok=True)
        tmp = self.file.with_name("mod.json.new")
        with open(tmp, "w", encoding="utf-8", newline="\n") as f:
            f.write(text_of(d) + "\n")
            f.flush()
            os.fsync(f.fileno())
        os.replace(tmp, self.file)
        self.switch_on(d["default"])

    def switch_on(self, default):
        """Someone who swaps an engine wants it in the game: a switch that says otherwise in settings.sh goes."""
        sh = self.gt5 / "settings.sh"
        if default is True and not sh.is_file():
            return
        sys.path.insert(0, str(Path(__file__).resolve().parent.parent / "linux"))
        try:
            from settings_menu import SettingsFile
        except ImportError:
            return
        s = SettingsFile(str(sh))
        v = s.get(SWITCH)[1]
        if v != "0" if v else default is True:
            return
        s.put(SWITCH, None if default is True else "export %s=1" % SWITCH)
        s.save()


# ---- words ------------------------------------------------------------------------------------------------------

def n0(v):
    return "{:,.0f}".format(v)


def name_of(cars, label):
    return cars[label].full if label in cars else nice(label)


def line_of(cars, mod, label):
    e = mod.get(label, "engine")
    return name_of(cars, label) + (" with the engine of " + name_of(cars, e) if e else "")


def said(cars, mod, label):
    """What a swap changes, in two lines."""
    a, e = cars[label], mod.get(label, "engine")
    b = cars.get(e, a)
    what = "engine" if mod.get(label, "gearbox") != e else "engine and gearbox"
    bits = []
    for name, was, now, unit in (("power", a.ps, b.ps, "PS"), ("torque", a.kgfm, b.kgfm, "kgfm"), ("rev limit", a.rpm, b.rpm, "rpm"),
                                 ("weight", a.kg, num(mod.get(label, "weight")) or a.kg, "kg"),
                                 ("on the front wheels", a.front, num(mod.get(label, "front_weight")) or a.front, "%")):
        if was > 0 and now > 0 and was != now:
            p = (lambda v: "%.1f" % v) if name == "torque" else n0
            bits.append("%s %s -> %s %s" % (name, p(was), p(now), unit))
    own = ", its own sound" if mod.get(label, "engine_sound") == label else ""
    return "%s has the %s of the %s%s\n  %s" % (a.full, what, name_of(cars, e), own, ", ".join(bits))


def ideas(gt5, cars, mod):
    out = []
    for w in (x[0].split() for x in rows(Path(gt5) / "config" / "engine_ideas.txt")):
        if len(w) == 2 and w[0] in cars and w[1] in cars and not mod.of(w[0]):
            out.append(w)
    return out


# ---- asking -----------------------------------------------------------------------------------------------------

def ask(question):
    try:
        return input(question).strip()
    except EOFError:
        print()
        return ""


def pick(cars, typed, question, asking, without=""):
    """One car from a part of its name; asks on while there are several. None: nothing typed."""
    while True:
        if not typed:
            typed = ask(question) if asking else ""
            if not typed:
                return None
        hits = [c for c in matches(cars, typed) if c.label != without and (not without or c.ps > 0)]
        if without and hits and all((c.full.replace(" (standard)", ""), c.ps, c.kgfm) == (hits[0].full, hits[0].ps, hits[0].kgfm) for c in hits):
            return hits[0]                                       # the same engine, whichever of them it comes from
        if len(hits) == 1:
            return hits[0]
        if not hits or len(hits) > 25:
            why = "No car with \"%s\" in its name." % typed if not hits else "%d cars have \"%s\" in their name: type more of it." % (len(hits), typed)
            if not asking:
                raise Fail(why)
            print(why)
            typed = ""
            continue
        if not asking:                                           # (the name in brackets is always one car's alone)
            raise Fail("Several cars have \"%s\" in their name:\n" % typed + "\n".join("  %s  (%s)" % (c.full, c.label) for c in hits))
        print("Which one?")
        for i, c in enumerate(hits, 1):
            print("  %2d  %s, %s PS" % (i, c.full, n0(c.ps)))
        typed = ask("Number, or more of the name: ")
        if typed.isdigit() and 1 <= int(typed) <= len(hits):
            return hits[int(typed) - 1]


def make(cars, mod, car, engine, own_gearbox=False, own_sound=False):
    mod.put(cars, car, engine)
    if own_gearbox:
        mod.set(car, "gearbox", None)
    if own_sound:
        mod.set(car, "engine_sound", car)
    mod.save()
    print(said(cars, mod, car))


def one_swap(cars, mod, car):
    """A swap that is there: what it does, and what can be done with it."""
    print(said(cars, mod, car) if car in cars else line_of(cars, mod, car))
    engine = mod.get(car, "engine")
    own_box, own_sound = mod.get(car, "gearbox") == "", mod.get(car, "engine_sound") == car
    l = ["Another engine", "The gearbox: " + ("its own" if own_box else "the engine's"), "The sound: " + ("its own" if own_sound else "the engine's"), "Take it out"]
    if car not in cars or not engine:
        l = l[3:]
    for i, x in enumerate(l, 1):
        print("  %d  %s" % (i, x))
    a = ask("Number, or Enter to go back: ")
    what = l[int(a) - 1][:8] if a.isdigit() and 1 <= int(a) <= len(l) else ""
    if what == "Another ":
        b = pick(cars, "", "Whose engine? Any part of the name: ", True, car)
        if b:
            make(cars, mod, car, b.label, own_box, own_sound)
    elif what in ("The gear", "The soun"):
        if what == "The gear":
            mod.set(car, "gearbox", engine if own_box else None)
        else:
            mod.set(car, "engine_sound", None if own_sound else car)
        mod.save()
        print(said(cars, mod, car))
    elif what:
        out(cars, mod, [car])


def out(cars, mod, labels):
    for x in labels:
        mod.cars.pop(x, None)
        print("%s has its own engine again." % name_of(cars, x))
    mod.save()


def talk(gt5, cars, mod):
    while True:
        have, some = mod.swapped(), ideas(gt5, cars, mod)
        print("\nYour engine swaps:" if have else "\nAny car's engine in any other car.")
        for i, x in enumerate(have, 1):
            print("  %2d  %s" % (i, line_of(cars, mod, x)))
        if some:
            print("Ideas:")
        for i, (a, b) in enumerate(some, len(have) + 1):
            print("  %2d  %s with the engine of %s, %s PS" % (i, cars[a].full, cars[b].full, n0(cars[b].ps)))
        typed = ask("A number, or any part of a car's name (Enter: done): ")
        if not typed:
            break
        print()
        if typed.isdigit() and 1 <= int(typed) <= len(have):
            one_swap(cars, mod, have[int(typed) - 1])
            continue
        if typed.isdigit() and len(have) < int(typed) <= len(have) + len(some):
            make(cars, mod, *some[int(typed) - len(have) - 1])
            continue
        a = pick(cars, typed, "Which car? Any part of the name: ", True)
        if a and mod.of(a.label):
            one_swap(cars, mod, a.label)
        elif a:
            b = pick(cars, "", "%s. Whose engine? Any part of the name: " % a.full, True, a.label)
            if b:
                make(cars, mod, a.label, b.label)
    if mod.swapped():
        print("The next start of the game has them.")


def main(argv=None):
    ap = argparse.ArgumentParser(prog=AGAIN, description="Any car's engine in any other car.",
                                 epilog='Examples: swap "500 f 68" enzo     swap list     swap out "500 f"     swap out all     swap find skyline')
    ap.add_argument("words", nargs="*", help="the car and the car its engine comes from (any part of a name), or: list, out <car>, find <name>")
    ap.add_argument("--own-gearbox", action="store_true", help="the car keeps its own gearbox")
    ap.add_argument("--own-sound", action="store_true", help="the car keeps its own sound")
    ap.add_argument("--gt5", default=str(ROOT), help=argparse.SUPPRESS)
    a = ap.parse_args(argv)
    for s in (sys.stdout, sys.stderr):
        try:                                                     # a terminal that can't show a letter gets a mark for it
            s.reconfigure(errors="replace")
        except (AttributeError, ValueError):
            pass
    asking = sys.stdin.isatty() and sys.stdout.isatty() or os.environ.get("GT5_SWAP_ASK") == "1"
    w = a.words
    try:
        mod, cars = Mod(a.gt5), read_cars(a.gt5)
        if w[:1] == ["out"] and len(w) == 2:                     # (also without the lists)
            have = {x: cars.get(x) or Car(x) for x in mod.swapped()}
            labels = list(have) if w[1] == "all" else [pick(have, w[1], "", asking)]
            if not have:
                print("No car has another one's engine.")
            elif labels != [None]:
                out(cars, mod, labels if w[1] == "all" else [labels[0].label])
            return 0
        if w == ["list"]:
            print("\n".join(line_of(cars, mod, x) for x in mod.swapped()) or "No car has another one's engine.")
            return 0
        if not cars:
            raise Fail(NO_LISTS)
        if w[:1] == ["find"] and len(w) > 1:
            hits = matches(cars, " ".join(w[1:]))
            print("\n".join("%s, %s PS" % (c.full, n0(c.ps)) for c in hits) or "No car with that in its name.")
        elif not w and asking:
            talk(a.gt5, cars, mod)
        elif len(w) == 2 and w[0] != "out":
            c = pick(cars, w[0], "Which car? Any part of the name: ", asking)
            e = c and pick(cars, w[1], "Whose engine? Any part of the name: ", asking, c.label)
            if e:
                make(cars, mod, c.label, e.label, a.own_gearbox, a.own_sound)
                print("The next start of the game has it. To take it out: %s out %s" % (AGAIN, c.label))
        else:
            ap.print_usage()
            return 2
    except Fail as e:
        print(e)
        return 1
    except KeyboardInterrupt:                                    # every change is saved already
        print()
    return 0


if __name__ == "__main__":
    sys.exit(main())
